#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace resonanz {
constexpr float ceiling = 0.966050879f; // -0.3 dBFS sample peak
inline float finiteSample(float x) noexcept {
    return std::isfinite(x) && std::abs(x) >= 1.0e-20f ? x : 0.0f;
}
inline float protectOutput(float x, bool softClip) noexcept {
    x = finiteSample(x);
    if (softClip) {
        const float knee = ceiling * 0.82f;
        const float a = std::abs(x);
        if (a > knee)
            x = std::copysign(knee + (ceiling - knee) * std::tanh((a - knee) / (ceiling - knee)), x);
    }
    return finiteSample(std::clamp(x, -ceiling, ceiling));
}

// Impulse-invariant damped mechanical modes. Each mode solves the sampled
// response of m*x'' + c*x' + k*x = F. The force adds asymmetric nonlinear
// stiffness, yielding even and odd harmonics before exciting virtual modes.
// This is a modal physical model, not a model of a specific commercial circuit.
class Mode {
public:
    void prepare(double sampleRate, double frequency, double q) noexcept {
        constexpr double pi = 3.14159265358979323846;
        frequency = std::min(frequency, sampleRate * 0.42);
        const double omega = 2.0 * pi * frequency / sampleRate;
        const double radius = std::exp(-omega / (2.0 * q));
        a = 2.0 * radius * std::cos(omega);
        b = radius * radius;
        gain = 1.0 - radius;
        reset();
    }
    float tick(float force) noexcept {
        const double y = gain * force + a * y1 - b * y2;
        if (!std::isfinite(y) || std::abs(y) > 64.0) { reset(); return 0.0f; }
        y2 = y1;
        y1 = std::abs(y) < 1.0e-20 ? 0.0 : y;
        return static_cast<float>(y1);
    }
    void reset() noexcept { y1 = y2 = 0.0; }
private:
    double a = 0.0, b = 0.0, gain = 0.0, y1 = 0.0, y2 = 0.0;
};

class ExciterDSP {
public:
    void prepare(double sampleRate) noexcept {
        rate = std::isfinite(sampleRate) && sampleRate >= 8000.0 ? sampleRate : 48000.0;
        constexpr std::array<double, 3> midF { 2800.0, 4200.0, 5900.0 };
        constexpr std::array<double, 3> highF { 7800.0, 10200.0, 13200.0 };
        for (std::size_t i = 0; i < 3; ++i) {
            mid[i].prepare(rate, midF[i], 1.8);
            high[i].prepare(rate, highF[i], 1.4);
        }
        constexpr double pi = 3.14159265358979323846;
        midPole = static_cast<float>(std::exp(-2.0 * pi * 1800.0 / rate));
        highPole = static_cast<float>(std::exp(-2.0 * pi * 6000.0 / rate));
        reset();
    }
    void reset() noexcept {
        midLow = highLow = 0.0f;
        for (auto& m : mid) m.reset();
        for (auto& m : high) m.reset();
    }
    float tick(float input, float midAmount, float highAmount) noexcept {
        if (!std::isfinite(input)) { reset(); return 0.0f; }
        input = std::clamp(finiteSample(input), -8.0f, 8.0f);
        midLow = finiteSample((1.0f - midPole) * input + midPole * midLow);
        highLow = finiteSample((1.0f - highPole) * input + highPole * highLow);
        midAmount = std::clamp(finiteSample(midAmount), 0.0f, 1.0f);
        highAmount = std::clamp(finiteSample(highAmount), 0.0f, 1.0f);
        const float m = force(input - midLow, midAmount);
        const float h = force(input - highLow, highAmount);
        float wetM = 0.0f, wetH = 0.0f;
        for (std::size_t i = 0; i < 3; ++i) {
            wetM += mid[i].tick(m);
            wetH += high[i].tick(h);
        }
        return finiteSample(input + 0.38f * (midAmount * wetM + highAmount * wetH));
    }
private:
    static float force(float x, float amount) noexcept {
        const float stiffness = 1.0f + 5.0f * amount;
        return std::tanh(stiffness * (x + 0.22f * x * x)) - std::tanh(x);
    }
    double rate = 48000.0;
    std::array<Mode, 3> mid, high;
    float midLow = 0.0f, highLow = 0.0f, midPole = 0.0f, highPole = 0.0f;
};
}
