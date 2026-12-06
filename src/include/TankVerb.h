#pragma once
#include <array>
#include <cstddef>

#include "BucketBrigadeDelay.h"
#include "DspCommon.h"

namespace bird
{
static_assert(NUM_DELAYS > 1, "TankVerb spreads lengths over at least two delay lines");

class TankVerb
{
public:
	// Hands the reverb NUM_DELAYS * samplesPerDelay floats of memory, borrowed
	// and never owned. samplesPerDelay must be a power of two. Clears the
	// memory, so call it only once the memory is usable (e.g. after SDRAM init).
	// Precondition: init() must be called before update()
	bool init(float *memory, size_t samplesPerDelay);

	// How many of the NUM_DELAYS delay lines are mixed into the output (1..NUM_DELAYS)
	void setNumDelays(size_t numDelays);
	void setCutoff(float cutoffFrequency);
	void setLength(size_t length);
	void setGain(float gain);
	void setSpread(float spread);

	void update(const float *input, float *output, size_t count);

private:
	// Spreads the delay lengths evenly from the room size down to mSpread * room size
	void updateLengths();

	size_t mCurrentNumDelays = NUM_DELAYS;
	float mSpread = 0.f; // 0: lengths spread from room size to 0, 1: all equal
	size_t mMaxRoomSize = 0; // 0 until init() succeeded
	size_t mCurrentRoomSize = 0;

	std::array<BucketBrigadeDelay, NUM_DELAYS> mDelays;
	float mScratch[AUDIO_BLOCK_SIZE]; // output of one delay line, per block
};

} // namespace bird
