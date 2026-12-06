#include "DaisyDuino.h"

#include <DaisyDSP.h>
#include <AudioClass.h>

#include "AssignButton.h"
#include "DspCommon.h"
#include "FootSwitch.h"
#include "filters/KnobSmoother.h"
#include "TapTempo.h"
#include "TankVerb.h"

namespace bird
{
enum KnobType {FEEDBACK, LENGTH, SPREAD, CUTOFF, COUNT};
constexpr int knobDefaultPins[KnobType::COUNT] = {A0, A1, A2, A3};
int knobPinAssignment[KnobType::COUNT] = {A0, A1, A2, A3};
int lastKnobState[KnobType::COUNT] = {0};

// False while waiting for the user to pick which knob the foot pedal replaces
bool isRunning = true;

constexpr float maxCutoffFrequency = 28000.f;
constexpr float minCutoffFrequency = 500.f;
constexpr long refreshMs = 10;
constexpr long assignBlinkMs = 200; // LED toggle interval while waiting for a knob to assign the pedal to
constexpr long rangeBlinkMs = assignBlinkMs / 2; // LED toggle interval while calibrating the pedal range
constexpr float refreshRate = 1.f / (refreshMs * 0.001f);
constexpr long readResolution = 10;
constexpr float resolutionScaleFactor = 1 << readResolution;

constexpr int ASSIGN_SW = D22;
constexpr int EXPRESSION_PIN = A6;
constexpr int TAP_SW = D20;
constexpr int BYPASS_SW = D21;
constexpr int LED_PIN = D19;

DaisyHardware hw;
TankVerb tankVerb;
FootSwitch bypassSwitch(BYPASS_SW, INPUT_PULLDOWN, refreshRate);
TapTempo tapTempo(TAP_SW, INPUT_PULLDOWN);
AssignButton assignButton(ASSIGN_SW, INPUT_PULLDOWN);

// Delay memory lives in the 64 MB external SDRAM; internal RAM_D1 is only 512 KB.
// SDRAM is NOLOAD and not usable before DAISY.init(), so it is neither
// zero-initialised nor constructed: TankVerb::init() clears it.
static float DSY_SDRAM_BSS gDelayMemory[NUM_DELAYS * MAX_DELAY_LENGTH];

static float linToExp(float value)
{
	return expf(2 * value - 1.854f) - 0.1565f;
}

// Foot pedal position in <0, 1>, range-corrected by the assign button; refreshed once per loop()
float pedalValue = 0.f;

// Raw knob position in <0, 1>, or the foot pedal if it is assigned to this knob
static float readKnob(KnobType knob)
{
	if(knobPinAssignment[knob] == EXPRESSION_PIN) {
		return pedalValue;
	}
	return analogRead(knobPinAssignment[knob]) / resolutionScaleFactor;
}

// Filtered knob positions, refreshed once per run()
KnobSmoother knobSmoothers[KnobType::COUNT];
float knobs[KnobType::COUNT] = {0.f};

void AudioCallback(float** in, float** out, size_t size) {
	if (true) //(bypassSwitch.getToggleState())
	{
		DAISY.SetAudioBlockSize(AUDIO_BLOCK_SIZE);
		tankVerb.update(in[1], out[1], size);
		out[0] = out[1];
	} else
	{
		DAISY.SetAudioBlockSize(16);
		out[0] = in[0];
		out[1] = in[1];
	}
}

void setup() {
	pinMode(LED_PIN, OUTPUT);

	analogReadResolution(readResolution);

	hw = DAISY.init(DAISY_SEED, AUDIO_SR_48K);

	// Must come after DAISY.init() (SDRAM ready) and before DAISY.begin() (audio running)
	tankVerb.init(gDelayMemory, MAX_DELAY_LENGTH);

	DAISY.SetAudioBlockSize(AUDIO_BLOCK_SIZE);
	DAISY.begin(AudioCallback);
}

// While tapped, the reverb length follows the tap tempo instead of the LENGTH knob.
// Moving the LENGTH knob by more than this hands control back to the knob.
constexpr float lengthKnobTakeover = 0.05f;
bool tapTempoActive = false;
float lengthKnobAtTap = 0.f;

static void updateBypass() {
	bypassSwitch.update();
}

static void updateLed() {
	if(assignButton.getState() == AssignButton::ButtonState::LEARN_RANGE) {
		// Blink while the pedal range is being calibrated
		digitalWrite(LED_PIN, (millis() / rangeBlinkMs) % 2);
	} else {
		digitalWrite(LED_PIN, bypassSwitch.getToggleState());
	}
}

static void updateKnobs() {
	for(int i=0; i<KnobType::COUNT; ++i) {
		knobs[i] = knobSmoothers[i].update(readKnob(static_cast<KnobType>(i)));
	}
}

static void updateTapTempo() {
	tapTempo.update();
	if(tapTempo.hasNewTempo()) {
		tapTempoActive = true;
		lengthKnobAtTap = knobs[LENGTH];
	} else if(tapTempoActive && fabsf(knobs[LENGTH] - lengthKnobAtTap) > lengthKnobTakeover) {
		tapTempoActive = false;
	}
}

// Snapshot of the physical knob positions, used by assignPedal() to detect which knob was moved
static void recordKnobState() {
	for(int i=0; i<KnobType::COUNT; ++i) {
		lastKnobState[i] = analogRead(knobDefaultPins[i]);
	}
}

static size_t computeReverbLength() {
	if(tapTempoActive) {
		const float samples = tapTempo.getIntervalMs() * 0.001f * SAMPLE_RATE;
		return static_cast<size_t>(std::clamp(samples, static_cast<float>(MIN_DELAY_LENGTH), static_cast<float>(MAX_DELAY_LENGTH)));
	}
	const float length = linToExp(knobs[LENGTH]);
	return static_cast<size_t>(lerp(length, MIN_DELAY_LENGTH, MAX_DELAY_LENGTH));
}

static void updateTankVerb() {
	tankVerb.setGain(knobs[FEEDBACK] * 1.5f);

	const float cutoff = linToExp(linToExp(knobs[CUTOFF])); // applied twice for a harder slope
	tankVerb.setCutoff(cutoff * maxCutoffFrequency + minCutoffFrequency);

	tankVerb.setLength(computeReverbLength());
	tankVerb.setSpread(knobs[SPREAD]);
}

void run() {

	updateBypass();
	updateLed();
	updateKnobs();
	updateTapTempo();
	recordKnobState();
	updateTankVerb();
}

void assignPedal() {
	// Maps the foot pedal to one of the 4 potentiometers. User can select to which potentiometer the pedal is mapped by moving one of the 4 potentiometers.
	digitalToggle(LED_PIN);
	for(int i=0; i<KnobType::COUNT; ++i) {
		knobPinAssignment[i] = knobDefaultPins[i];
	}

	for(int i=0; i<KnobType::COUNT; ++i) {
		const int moved = abs(static_cast<int>(analogRead(knobPinAssignment[i])) - lastKnobState[i]);
		if(moved > 0.1f * resolutionScaleFactor) {
			// If this potentiometer was moved by a significant enough amount, map the foot pedal to this potentiometer
			knobPinAssignment[i] = EXPRESSION_PIN;
			isRunning = true;
			return;
		}
	}
}

void updateAssignButton() {
	using ButtonState = AssignButton::ButtonState;
	static ButtonState lastButtonState = ButtonState::RELEASED;

	pedalValue = assignButton.update(analogRead(EXPRESSION_PIN) / resolutionScaleFactor);
	const ButtonState buttonState = assignButton.getState();

	if(buttonState != lastButtonState) {
		if(buttonState == ButtonState::LEARN_KNOB) {
			// Press: wait for a knob to be moved (continues after release)
			isRunning = false;
		} else if(buttonState == ButtonState::LEARN_RANGE) {
			// Long press means the user is learning the pedal range, not picking a knob
			isRunning = true;
		}
	}
	lastButtonState = buttonState;
}

void loop()
{
	updateAssignButton();

	if(isRunning) {
		run();
		delay(refreshMs);
	} else {
		assignPedal();
		delay(assignBlinkMs);
	}
}

} // namespace bird

// Arduino entry points must live in the global namespace
void setup()
{
	bird::setup();
}

void loop()
{
	bird::loop();
}
