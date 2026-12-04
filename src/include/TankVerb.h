#pragma once
#include <array>
#include <cstddef>

#include "BucketBrigadeDelay.h"
#include "DspCommon.h"

class TankVerb
{
public:
	TankVerb();

	// Hands the reverb NUM_DELAYS * samplesPerDelay floats of memory, borrowed
	// and never owned. samplesPerDelay must be a power of two. Clears the
	// memory, so call it only once the memory is usable (e.g. after SDRAM init).
	// Precondition: init() must be called before update()
	bool init(float *memory, size_t samplesPerDelay);

	void setNumDelays(unsigned int num_delays);
	void setCutoff(float cutoffFrequency);
	void setLength(unsigned length);
	void setGain(float gain);
	void setSpread(float spread);

	void update(const float *const input, float *output, unsigned count);

	float tmp[AUDIO_BLOCK_SIZE];

private:
	// Spreads the delay lengths evenly from the room size down to mSpread * room size
	void updateLengths();

	unsigned int mCurrentNumDelays;
	unsigned int mMaxDelayNumber;
	float mSpread = 0.f; // 0: lengths spread from room size to 0, 1: all equal
	size_t mMaxRoomSize;
	size_t mCurrentRoomSize;

	std::array<BucketBrigadeDelay, NUM_DELAYS> mDelays;
};
