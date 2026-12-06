#include "TankVerb.h"

#include <algorithm>

namespace bird
{
bool TankVerb::init(float *memory, size_t samplesPerDelay)
{
	for (size_t i = 0; i < mDelays.size(); ++i)
	{
		if (!mDelays[i].init(memory + i * samplesPerDelay, samplesPerDelay))
		{
			return false;
		}
	}

	mMaxRoomSize = samplesPerDelay;
	setLength(samplesPerDelay);
	return true;
}

void TankVerb::setNumDelays(size_t numDelays)
{
	if (numDelays == 0 || numDelays > mDelays.size())
	{
		return;
	}

	mCurrentNumDelays = numDelays;
}

void TankVerb::setCutoff(float cutoffFrequency)
{
	for (auto &delay : mDelays)
	{
		delay.setCutoff(cutoffFrequency);
	}
}

void TankVerb::setLength(size_t length)
{
	if (mMaxRoomSize == 0)
	{
		return; // not initialised yet
	}

	mCurrentRoomSize = std::min(length, mMaxRoomSize - 1);
	updateLengths();
}

void TankVerb::updateLengths()
{
	if (mMaxRoomSize == 0)
	{
		return; // not initialised yet
	}

	const float room = static_cast<float>(mCurrentRoomSize);
	const float minLength = mSpread * room;
	const float step = (room - minLength) / static_cast<float>(mDelays.size() - 1);
	for (size_t i = 0; i < mDelays.size(); ++i)
	{
		mDelays[i].setLength(room - static_cast<float>(i) * step);
	}
}

void TankVerb::setGain(float gain)
{
	for (auto &delay : mDelays)
	{
		delay.setGain(gain);
	}
}

void TankVerb::setSpread(float spread)
{
	// Potentiometers rarely reach their maximum, so snap the top end to 1
	// to make the "all lengths equal" sound reachable
	mSpread = spread > 0.965f ? 1.f : std::max(spread, 0.f);
	updateLengths();
}

void TankVerb::update(const float *input, float *output, size_t count)
{
	if (input == nullptr || output == nullptr || count != AUDIO_BLOCK_SIZE)
	{
		return;
	}

	std::fill(output, output + AUDIO_BLOCK_SIZE, 0.f);
	const float scale = 1.f / static_cast<float>(mCurrentNumDelays);
	for (size_t d = 0; d < mCurrentNumDelays; ++d)
	{
		mDelays[d].update(input, mScratch, AUDIO_BLOCK_SIZE);

		for (size_t i = 0; i < AUDIO_BLOCK_SIZE; ++i)
		{
			output[i] += mScratch[i] * scale * 4;
		}
	}
}

} // namespace bird
