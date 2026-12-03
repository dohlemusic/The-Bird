#pragma once
#include <array>
#include <cstddef>

#include "BucketBrigadeDelay.h"
#include "DspCommon.h"

class TankVerb
{
public:
	TankVerb();

	void setNumDelays(unsigned int num_delays);
	void setCutoff(float cutoffFrequency);
	void setLength(unsigned length);
	void setGain(float gain);
	void setSpread(float spread);

	void update(const float *const input, float *output, unsigned count);

	float tmp[AUDIO_BLOCK_SIZE];

private:
	unsigned int mCurrentNumDelays;
	unsigned int mMaxDelayNumber;
	unsigned int mMinLength = AUDIO_BLOCK_SIZE;
	size_t mMaxRoomSize;
	size_t mCurrentRoomSize;

	std::array<BucketBrigadeDelay, NUM_DELAYS> mDelays;
};
