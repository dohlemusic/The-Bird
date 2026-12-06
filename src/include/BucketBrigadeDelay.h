#pragma once
#include <cstddef>

#include <DaisyDSP.h>

namespace bird
{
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
	static constexpr float kSlew = 0.0005f; // ~40 ms time constant
	static constexpr float kMaxStep = 0.5f; // caps bend at ~±1 octave
	// The bend itself is smoothed too (~5 ms), so a jump in the target length
	// glides into the pitch bend instead of switching pitch abruptly.
	// Must stay >= 4 * kSlew to avoid overshooting the target.
	static constexpr float kRateSlew = 0.004f;

	float readInterp(float delay) const;
	float maxDelay() const;

	daisysp::Tone mFilter;
	float *mBuf = nullptr;
	size_t mSize = 0;
	size_t mMask = 0;
	size_t mWrite = 0;
	float mDelay = 0.f;
	float mTarget = 0.f;
	float mRate = 0.f; // current change of mDelay per sample
	float mGain = 0.5f;
	float mUserCutoff = 20000.f;
	bool mIsReset = true;
};

} // namespace bird
