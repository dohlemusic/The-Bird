#include "BucketBrigadeDelay.h"

#include <algorithm>
#include <iterator>

BucketBrigadeDelay::BucketBrigadeDelay()
{
	mFilter.Init(SAMPLE_RATE);
	setGain(0.5f);
	setLength(MAX_DELAY_LENGTH - 4);
	mDelay = mTarget;
}

void BucketBrigadeDelay::setLength(float samples)
{
	mTarget = std::clamp(samples, kMinDelay, (float)(BUF_SIZE - 4));
}

void BucketBrigadeDelay::setCutoff(float hz)
{
	mUserCutoff = hz;
}

bool BucketBrigadeDelay::setGain(float g)
{
	if (g > 1.1f) return false;
	mGain = g;
	return true;
}

void BucketBrigadeDelay::update(const float *input, float *output, size_t blockSize)
{
	updateFilter(); // once per block is plenty

	for (size_t i = 0; i < blockSize; ++i)
	{
		// Slew-limited delay time: this acts like the BBD pitch bend.
		float step = (mTarget - mDelay) * kSlew;
		mDelay += std::clamp(step, -kMaxStep, kMaxStep);

		float wet = readInterp(mDelay);
		wet = softClip(wet);
		wet = mFilter.Process(wet);

		mBuf[mWrite] = input[i] + wet * mGain;

		// A trick to avoid using expensive modulo to wrap around the ring buffer
		mWrite = (mWrite + 1) & MASK; 
		
		output[i] = 0.5f * (input[i] + wet);
	}
	mIsReset = false;
}

void BucketBrigadeDelay::reset()
{
	if (mIsReset) return;
	std::fill(std::begin(mBuf), std::end(mBuf), 0.f);
	mFilter.Init(SAMPLE_RATE);
	mIsReset = true;
}

float BucketBrigadeDelay::softClip(float x)
{
	x = std::clamp(x, -1.f, 1.f);
	return 1.5f * (x - x * x * x * (1.f / 3.f));
}

float BucketBrigadeDelay::readInterp(float delay) const
{
	float pos = static_cast<float>(mWrite) - delay;
	if (pos < 0.f) pos += BUF_SIZE;
	const size_t i0 = static_cast<size_t>(pos);
	const float frac = pos - static_cast<float>(i0);
	return lerp(frac, mBuf[i0 & MASK], mBuf[(i0 + 1) & MASK]);
}

void BucketBrigadeDelay::updateFilter()
{
	float cutoff = mUserCutoff;
	mFilter.SetFreq(cutoff);
}
