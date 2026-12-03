#pragma once
#include <cstddef>

#include <DaisyDSP.h>

#include "DspCommon.h"

class BucketBrigadeDelay
{
public:
	BucketBrigadeDelay();

	// length in samples at the audio rate
	void setLength(float samples);
	void setCutoff(float hz);
	bool setGain(float g);

	void update(const float *input, float *output, size_t blockSize);
	void reset();

private:
	static constexpr size_t BUF_SIZE = MAX_DELAY_LENGTH; // must be power of two
	static constexpr size_t MASK = BUF_SIZE - 1;
	static constexpr float kMinDelay = 2.f;
	static constexpr float kSlew = 0.0005f;             // ~40 ms time constant
	static constexpr float kMaxStep = 0.5f;             // caps bend at ~±1 octave
	static constexpr float kVirtualStages = 8192.f;     // "character", independent of buffer size

	static float softClip(float x);
	float readInterp(float delay) const;
	void updateFilter();

	daisysp::Tone mFilter;
	float mBuf[BUF_SIZE] = {};
	size_t mWrite = 0;
	float mDelay = 0, mTarget = 0;
	float mGain = 0.5f;
	float mUserCutoff = 20000.f;
	bool mIsReset = true;
};
