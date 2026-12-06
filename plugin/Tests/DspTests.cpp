#include "ExciterDSP.h"
#include <cstdlib>
#include <iostream>
#include <limits>
#include <random>

void require(bool condition, const char* name) {
    if (!condition) { std::cerr << "FAIL: " << name << '\n'; std::exit(1); }
}
int main() {
    using namespace resonanz;
    // Rules: output rejects NaN/Inf, suppresses denormals, never exceeds -0.3 dBFS.
    require(protectOutput(std::numeric_limits<float>::quiet_NaN(), true) == 0, "NaN output becomes zero");
    require(protectOutput(std::numeric_limits<float>::infinity(), false) == 0, "infinite output becomes zero");
    require(protectOutput(std::numeric_limits<float>::denorm_min(), false) == 0, "denormal output becomes zero");
    require(std::abs(ceiling - std::pow(10.0f, -0.3f / 20.0f)) < 1e-6f, "ceiling is -0.3 dBFS");
    require(protectOutput(10, false) == ceiling && protectOutput(-10, false) == -ceiling, "limiter caps both polarities");
    require(protectOutput(0.2f, true) == 0.2f, "soft clip preserves below-knee signal");
    require(protectOutput(1, true) < protectOutput(1, false), "soft clip knee differs from hard limiter");
    ExciterDSP dsp;
    std::mt19937 rng(123);
    std::uniform_real_distribution<float> noise(-4, 4);
    for (double rate : { 8000.0, 44100.0, 48000.0, 96000.0, 192000.0, 768000.0 }) {
        dsp.prepare(rate);
        for (int i = 0; i < 100000; ++i) {
            const float y = protectOutput(dsp.tick(noise(rng), 1, 1), true);
            require(std::isfinite(y) && std::abs(y) <= ceiling, "full-drive stress output is finite and bounded");
        }
        require(dsp.tick(std::numeric_limits<float>::quiet_NaN(), 1, 1) == 0, "invalid input resets model");
        require(std::isfinite(dsp.tick(0.1f, 1, 1)), "model recovers after invalid input");
    }
    dsp.prepare(192000);
    double difference = 0;
    for (int i = 0; i < 20000; ++i) {
        const float x = 0.25f * std::sin(2.0 * 3.141592653589793 * 3000.0 * i / 192000.0);
        difference += std::abs(dsp.tick(x, 1, 1) - x);
    }
    require(difference > 1.0, "modal excitation actually changes audio");
    dsp.prepare(48000);
    require(dsp.tick(0.2f, 0, 0) == 0.2f, "zero excitation preserves dry audio");
    std::cout << "All DSP safety and model tests passed.\n";
}
