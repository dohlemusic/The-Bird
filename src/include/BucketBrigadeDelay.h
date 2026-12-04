#pragma once
#include <cstddef>

#include <DaisyDSP.h>

#include "DspCommon.h"

class BucketBrigadeDelay
{
public:
	BucketBrigadeDelay();

	// Hands the delay its sample memory, which it borrows and never owns.
	// size must be a power of two. The buffer is cleared here, so call this
	// only once the memory is usable (e.g. after SDRAM init). Returns false
	// if the buffer is unusable.
	// Precondition: init() must be called before update() and reset()
	bool init(float *buffer, size_t size);

	// length in samples at the audio rate
	void setLength(float samples);
	void setCutoff(float hz);
	bool setGain(float g);

	void update(const float *input, float *output, size_t blockSize);
	void reset();

private:
	static constexpr float kMinDelay = 2.f;
	static constexpr float kSlew = 0.0005f;             // ~40 ms time constant
	static constexpr float kMaxStep = 0.5f;             // caps bend at ~±1 octave
	static constexpr float kVirtualStages = 8192.f;     // "character", independent of buffer size

	static float softClip(float x);
	float readInterp(float delay) const;
	void updateFilter();
	float maxDelay() const;

	daisysp::Tone mFilter;
	float *mBuf = nullptr;
	size_t mSize = 0;
	size_t mMask = 0;
	size_t mWrite = 0;
	float mDelay = 0, mTarget = 0;
	float mGain = 0.5f;
	float mUserCutoff = 20000.f;
	bool mIsReset = true;
};
