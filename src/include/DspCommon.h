#pragma once
#include <algorithm>
#include <cstddef>

namespace bird
{
static constexpr float SAMPLE_RATE = 48000;
static constexpr size_t AUDIO_BLOCK_SIZE = 256;

static constexpr size_t NUM_DELAYS = 8;
static constexpr size_t MAX_DELAY_LENGTH = 65536 * 2;
static constexpr size_t MIN_DELAY_LENGTH = 24;

// Cubic soft clipper: tanh-like inside <-1, 1>, saturating at ±1 outside of it
inline float softClip(float x)
{
	x = std::clamp(x, -1.f, 1.f);
	return 1.5f * (x - x * x * x * (1.f / 3.f));
}

// Linear interpolation between y0 (x = 0) and y1 (x = 1)
inline float lerp(float x, float y0, float y1)
{
	return y0 + x * (y1 - y0);
}

} // namespace bird
