#include "BucketBrigadeDelay.h"
#include "DspCommon.h"

#include <algorithm>

BucketBrigadeDelay::BucketBrigadeDelay()
{
	mFilter.Init(SAMPLE_RATE);
	setGain(0.5f);
}

bool BucketBrigadeDelay::init(float *buffer, size_t size)
{
	const bool isPowerOfTwo = size != 0 && (size & (size - 1)) == 0;
	if (buffer == nullptr || !isPowerOfTwo || size < 8)
	{
		mBuf = nullptr;
		mSize = mMask = 0;
		return false;
	}

	mBuf = buffer;
	mSize = size;
	mMask = size - 1;
	mWrite = 0;
	mTarget = mDelay = maxDelay();

	mIsReset = false; // force the clear, the memory may hold garbage
	reset();
	return true;
}

float BucketBrigadeDelay::maxDelay() const
{
	// Keep a few samples of headroom for the interpolated read
	return mSize > MIN_DELAY_LENGTH ? static_cast<float>(mSize - MIN_DELAY_LENGTH) : MIN_DELAY_LENGTH;
}

void BucketBrigadeDelay::setLength(float samples)
{
	mTarget = std::clamp(samples, (float)MIN_DELAY_LENGTH, maxDelay());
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
		mWrite = (mWrite + 1) & mMask;
		
		output[i] = 0.5f * (input[i] + wet);
	}
	mIsReset = false;
}

void BucketBrigadeDelay::reset()
{
	if (mIsReset) return;
	std::fill(mBuf, mBuf + mSize, 0.f);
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
	if (pos < 0.f) pos += static_cast<float>(mSize);
	const size_t i0 = static_cast<size_t>(pos);
	const float frac = pos - static_cast<float>(i0);
	return lerp(frac, mBuf[i0 & mMask], mBuf[(i0 + 1) & mMask]);
}

void BucketBrigadeDelay::updateFilter()
{
	float cutoff = mUserCutoff;
	mFilter.SetFreq(cutoff);
}
