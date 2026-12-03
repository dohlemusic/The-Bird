#pragma once
#include <cstddef>

static constexpr float SAMPLE_RATE = 48000;
static constexpr size_t AUDIO_BLOCK_SIZE = 256;

static constexpr size_t NUM_DELAYS = 4;
static constexpr size_t MAX_DELAY_LENGTH = 16384;
static constexpr size_t MIN_DELAY_LENGTH = 16;

// Very similar to tanh in <-1, 1> range and decaying to 0 outside of that range
inline float softClip(float sample)
{
	return sample - 0.333333f * sample * sample * sample;
}

inline float lerp(float x, float y0, float y1)
{
	return y0 + x * ((y1 - y0));
}
