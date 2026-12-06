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

// Cubic soft clipper: tanh-like inside <-2, 2>, saturating at ±1 outside of it
inline float softClip(float x)
{
	x = std::clamp(x, -2.f, 2.f);
	return .75f * (x - x * x * x * (1.f / 12.f));
}

// Linear interpolation between y0 (x = 0) and y1 (x = 1)
inline float lerp(float x, float y0, float y1)
{
	return y0 + x * (y1 - y0);
}

template <typename T> T remap(T x, T in_min, T in_max, T out_min, T out_max) {
  return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}
} // namespace bird
