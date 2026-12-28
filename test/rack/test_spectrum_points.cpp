// Regression checks for shared Fourier spectrum-coordinate calculations.
//
// Copyright 2026 Arhythmetic Units
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
// You should have received a copy of the GNU General Public License
// along with this program. If not, see <http://www.gnu.org/licenses/>.

#include "host.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <new>
#include <string>
#include "../../src/SpectrumAnalyzer.cpp"
#include "catch_amalgamated.hpp"

Plugin* plugin_instance = nullptr;

namespace {
thread_local bool track_allocations = false;
thread_local size_t allocation_count = 0;
}
// Keep both sides of the malloc/free pair out of line so GCC sees matching calls.
[[gnu::noinline]] void* operator new(size_t bytes) {
    if (track_allocations) ++allocation_count;
    if (void* value = std::malloc(bytes ? bytes : 1)) return value;
    throw std::bad_alloc();
}
void* operator new[](size_t bytes) { return ::operator new(bytes); }
[[gnu::noinline]] void operator delete(void* value) noexcept { std::free(value); }
void operator delete[](void* value) noexcept { ::operator delete(value); }
void operator delete(void* value, std::size_t) noexcept { ::operator delete(value); }
void operator delete[](void* value, std::size_t) noexcept { ::operator delete(value); }

TEST_CASE("Spectrum coordinates preserve per-channel magnitudes across settings") {
    rack::Context context;
    rack::contextSet(&context);
    context.engine = new rack::engine::Engine;
    // Destroy the module before the context destroys its engine.
    SpectrumAnalyzer module;
    for (const float rate : {44100.f, 96000.f}) {
        context.engine->setSampleRate(rate);
        module.onSampleRateChange();
        for (const size_t length : {128u, 2048u, 16384u}) {
            module.set_window_length(length);
            module.set_window_function(Fourier::Window::Function::Boxcar);
            module.set_slope(0.f);
            module.set_frequency_scale(FrequencyScale::Linear);
            module.set_magnitude_scale(MagnitudeScale::Linear);
            module.set_time_smoothing(0.f);
            module.set_frequency_smoothing(FrequencySmoothing::None);
            module.is_ac_coupled = false;
            rack::engine::Module::ProcessArgs args = {};
            args.sampleRate = rate;
            args.sampleTime = 1.f / rate;
            // Rack's engine normally marks inputs connected; setChannels()
            // intentionally leaves a disconnected input disconnected.
            for (int lane = 0; lane < 4; ++lane)
                module.inputs[SpectrumAnalyzer::INPUT_SIGNAL + lane].channels = 1;
            for (size_t sample = 0; sample < 2 * length + 8192; ++sample) {
                for (int lane = 0; lane < 4; ++lane) {
                    // Different DC and sinusoidal components expose lane swaps.
                    const float voltage = lane == 3 ? 0.f : (lane + 1) *
                        (0.2f + std::sin(2.f * M_PI * (lane + 3) * sample / length));
                    module.inputs[SpectrumAnalyzer::INPUT_SIGNAL + lane].setVoltage(voltage);
                }
                module.process(args);
            }
            const auto& snapshot = module.consume_display_spectrum();
            REQUIRE(snapshot.count == length / 2 + 1);
            std::array<std::vector<Vec>, 4> linear;
            for (size_t lane = 0; lane < 4; ++lane) {
                REQUIRE(snapshot.count <= snapshot.points[lane].size());
                linear[lane].resize(snapshot.count);
                std::copy_n(snapshot.points[lane].begin(), snapshot.count, linear[lane].begin());
            }
            for (size_t lane = 0; lane < 3; ++lane) {
                const auto peak = std::max_element(linear[lane].begin(), linear[lane].end(),
                    [](const Vec& a, const Vec& b) { return a.y < b.y; });
                REQUIRE(static_cast<size_t>(peak - linear[lane].begin()) == lane + 3);
            }
            for (const Vec& point : linear[3]) REQUIRE(point.y == 0.f);
            for (const float slope : {-3.f, 0.f, 3.f}) {
                for (const auto frequency : {FrequencyScale::Linear, FrequencyScale::Logarithmic}) {
                    for (const auto magnitude : {MagnitudeScale::Linear,
                            MagnitudeScale::Logarithmic60dB, MagnitudeScale::Logarithmic120dB}) {
                        module.set_slope(slope);
                        module.set_frequency_scale(frequency);
                        module.set_magnitude_scale(magnitude);
                        module.set_low_frequency(100.f);
                        module.set_high_frequency(10000.f);
                        Fourier::SpectrumCoordinates coordinates;
                        coordinates.bins = length / 2 + 1;
                        coordinates.sample_rate = rate;
                        coordinates.slope = slope;
                        coordinates.low_frequency = 100.f;
                        coordinates.high_frequency = 10000.f;
                        coordinates.frequency_scale = frequency;
                        coordinates.magnitude_scale = magnitude;
                        const float bins = length / 2.f + 1.f;
                        for (size_t bin = 0; bin < linear[0].size(); ++bin) {
                            const float normalized = bin / bins;
                            const float gain = Fourier::decibels2amplitude(slope *
                                std::log2(normalized * rate / 2000.f + std::numeric_limits<float>::epsilon()));
                            float expected_x = (normalized - 200.f / rate) / (19800.f / rate);
                            if (frequency == FrequencyScale::Logarithmic)
                                expected_x = std::copysign(std::sqrt(std::abs(expected_x)), expected_x);
                            simd::float_4 magnitudes;
                            for (size_t lane = 0; lane < 4; ++lane)
                                magnitudes.s[lane] = linear[lane][bin].y *
                                    Fourier::decibels2amplitude(12.f) * bins;
                            const auto points = coordinates.map(bin, magnitudes);
                            for (size_t lane = 0; lane < 4; ++lane) {
                                float expected_y = linear[lane][bin].y * gain;
                                if (magnitude != MagnitudeScale::Linear) {
                                    const float range = magnitude == MagnitudeScale::Logarithmic60dB ? 72.f : 132.f;
                                    expected_y = Fourier::amplitude2decibels(expected_y) / range + 1.f;
                                }
                                const Vec actual = points[lane];
                                REQUIRE(actual.x == Catch::Approx(expected_x).margin(1e-6f));
                                REQUIRE(actual.y == Catch::Approx(expected_y).epsilon(1e-5f).margin(1e-6f));
                            }
                        }
                    }
                }
            }
        }
    }
}

TEST_CASE("Scheduled SIMD spectra agree with independent scalar lanes") {
    Fourier::SpectrumAnalysis<simd::float_4> vector(16384, 32768);
    std::array<Fourier::SpectrumAnalysis<float>, 4> scalar{{
        Fourier::SpectrumAnalysis<float>(16384, 32768),
        Fourier::SpectrumAnalysis<float>(16384, 32768),
        Fourier::SpectrumAnalysis<float>(16384, 32768),
        Fourier::SpectrumAnalysis<float>(16384, 32768)}};
    for (size_t n : {4u, 128u, 2048u, 16384u}) {
        for (float octave : {0.f, 1.f/3.f, 2.5f}) {
            Fourier::SpectrumSettings settings;
            settings.length = n;
            settings.hop = n/2+3;
            settings.window = Fourier::Window::Function::Flattop;
            settings.sample_rate = 96000.f;
            settings.alpha = 0.7f;
            settings.octave = octave;
            vector.reset();
            REQUIRE(vector.configure(settings));
            for (auto& lane : scalar) { lane.reset(); REQUIRE(lane.configure(settings)); }
            std::vector<simd::float_4> actual(n/2+1);
            std::array<std::vector<float>, 4> expected;
            for (auto& lane : expected) lane.resize(n/2+1);
            for (size_t i = 0; i < 5*settings.hop; ++i) {
                simd::float_4 input;
                for (size_t lane = 0; lane < 4; ++lane)
                    input.s[lane] = lane == 3 ? 0.f : std::sin((lane+1)*0.07f*i)+0.1f*lane;
                const bool ready = vector.process(input, [&](size_t k, simd::float_4 value) { actual[k] = value; });
                for (size_t lane = 0; lane < 4; ++lane)
                    REQUIRE(scalar[lane].process(input.s[lane],
                        [&](size_t k, float value) { expected[lane][k] = value; }) == ready);
                if (ready) {
                    for (size_t k = 0; k < actual.size(); ++k)
                        for (size_t lane = 0; lane < 4; ++lane) {
                            CATCH_CAPTURE(n, octave, i, k, lane);
                            // Unnormalized sums scale with N. Rack fast-math may
                            // round scalar/SIMD products and magnitudes differently;
                            // compare per-sample amplitudes, including near-zero bins.
                            REQUIRE(actual[k].s[lane]/n == Catch::Approx(expected[lane][k]/n)
                                .margin(32*std::numeric_limits<float>::epsilon()));
                        }
                }
            }
        }
    }
}

TEST_CASE("SIMD quotas match scalar lanes through cache and hop transitions") {
    Fourier::SpectrumAnalysis<simd::float_4> vector(2048, 307);
    std::array<Fourier::SpectrumAnalysis<float>, 4> scalar{{
        Fourier::SpectrumAnalysis<float>(2048, 307),
        Fourier::SpectrumAnalysis<float>(2048, 307),
        Fourier::SpectrumAnalysis<float>(2048, 307),
        Fourier::SpectrumAnalysis<float>(2048, 307)}};
    size_t tick = 0;
    for (size_t n : {4u, 32u, 2048u, 128u}) {
        for (size_t hop : {1u, 3u, 37u, 307u}) {
            Fourier::SpectrumSettings settings;
            settings.length = n;
            settings.hop = hop;
            settings.window = hop % 3 ? Fourier::Window::Function::Hann
                                      : Fourier::Window::Function::BlackmanHarris;
            REQUIRE(vector.configure(settings));
            for (auto& lane : scalar) REQUIRE(lane.configure(settings));
            std::vector<simd::float_4> actual(n/2+1);
            std::array<std::vector<float>, 4> expected;
            for (auto& lane : expected) lane.resize(n/2+1);
            std::vector<size_t> emitted;
            emitted.reserve(n/2+1);
            for (size_t phase = 0; phase < 2*hop; ++phase, ++tick) {
                const bool capture = tick % 11 != 0;
                simd::float_4 input;
                for (size_t lane = 0; lane < 4; ++lane)
                    input.s[lane] = lane == 3 ? 0.f : std::sin((lane+1)*.071f*tick);
                emitted.clear();
                const bool ready = vector.process(input, [&](size_t k, simd::float_4 value) {
                    emitted.push_back(k);
                    actual[k] = value;
                }, capture);
                for (size_t lane = 0; lane < 4; ++lane) {
                    size_t index = 0;
                    REQUIRE(scalar[lane].process(input.s[lane], [&](size_t k, float value) {
                        REQUIRE(index < emitted.size());
                        REQUIRE(k == emitted[index++]);
                        expected[lane][k] = value;
                    }, capture) == ready);
                    REQUIRE(index == emitted.size());
                }
                for (size_t k : emitted) for (size_t lane = 0; lane < 4; ++lane) {
                    CATCH_CAPTURE(n, hop, phase, k, lane);
                    REQUIRE(actual[k].s[lane]/n == Catch::Approx(expected[lane][k]/n)
                        .margin(32*std::numeric_limits<float>::epsilon()));
                }
            }
        }
    }
}

TEST_CASE("Fourier publishes only complete curves and retains a held snapshot") {
    rack::Context context;
    rack::contextSet(&context);
    context.engine = new rack::engine::Engine;
    SpectrumAnalyzer module;
    module.set_window_length(128);
    module.set_hop_length(300);
    module.set_window_function(Fourier::Window::Function::Boxcar);
    module.set_slope(0.f);
    module.set_magnitude_scale(MagnitudeScale::Linear);
    module.is_ac_coupled = false;
    module.inputs[SpectrumAnalyzer::INPUT_SIGNAL].channels = 1;
    module.inputs[SpectrumAnalyzer::INPUT_SIGNAL].setVoltage(1.f);
    const auto hop = module.get_hop_length();
    rack::engine::Module::ProcessArgs args = {};
    args.sampleRate = module.get_sample_rate();
    args.sampleTime = 1.f/args.sampleRate;
    REQUIRE(module.consume_display_spectrum().count == 0);
    for (size_t i = 0; i < hop-1; ++i) module.process(args);
    REQUIRE(module.consume_display_spectrum().count == 0);
    module.process(args);
    const auto& held = module.consume_display_spectrum();
    REQUIRE(held.count == 65);
    const auto copy = held.points;
    module.set_window_length(2048);
    module.set_window_function(Fourier::Window::Function::Hann);
    for (size_t i = 0; i < 20*hop; ++i) module.process(args);
    REQUIRE(held.count == 65);
    for (size_t lane = 0; lane < 4; ++lane)
        for (size_t i = 0; i < held.count; ++i) {
            CHECK(held.points[lane][i].x == copy[lane][i].x);
            CHECK(held.points[lane][i].y == copy[lane][i].y);
        }
    REQUIRE(module.consume_display_spectrum().count == 1025);
    module.onReset();
    REQUIRE(module.consume_display_spectrum().count == 0);
}

TEST_CASE("Fourier processing and live analysis controls do not allocate") {
    rack::Context context;
    rack::contextSet(&context);
    context.engine = new rack::engine::Engine;
    SpectrumAnalyzer module;
    module.set_hop_length(512);
    rack::engine::Module::ProcessArgs args = {};
    args.sampleRate = module.get_sample_rate();
    args.sampleTime = 1.f/args.sampleRate;
    allocation_count = 0;
    track_allocations = true;
    for (size_t n : {128u, 16384u, 2048u}) {
        module.set_window_length(n);
        for (auto window : {Fourier::Window::Function::Boxcar, Fourier::Window::Function::Flattop}) {
            module.set_window_function(window);
            module.set_frequency_smoothing(window == Fourier::Window::Function::Boxcar
                ? FrequencySmoothing::None : FrequencySmoothing::_5_2);
            for (size_t i = 0; i < 3*module.get_hop_length(); ++i) module.process(args);
        }
    }
    track_allocations = false;
    CHECK(allocation_count == 0);
}

namespace {

/// Use finite, changing spectra in every lane so stale frames cannot pass silently.
void drive_fourier(SpectrumAnalyzer& module, size_t sample,
        const rack::engine::Module::ProcessArgs& args) {
    for (size_t lane = 0; lane < 4; ++lane)
        module.inputs[SpectrumAnalyzer::INPUT_SIGNAL + lane].setVoltage(
            0.3f * (lane + 1) + std::sin((lane + 1) * 0.071f * sample));
    module.process(args);
}

void configure_fourier(SpectrumAnalyzer& module) {
    module.set_window_length(128);
    module.set_hop_length(512);
    module.set_window_function(Fourier::Window::Function::Boxcar);
    module.set_slope(0.f);
    module.set_frequency_scale(FrequencyScale::Linear);
    module.set_magnitude_scale(MagnitudeScale::Linear);
    module.set_time_smoothing(0.f);
    module.set_frequency_smoothing(FrequencySmoothing::None);
    module.is_ac_coupled = false;
    for (size_t lane = 0; lane < 4; ++lane)
        module.inputs[SpectrumAnalyzer::INPUT_SIGNAL + lane].channels = 1;
}

/// Identical modules with identical input must publish identical complete curves.
void require_same_curve(const SpectrumAnalyzer::DisplaySpectrum& actual,
        const SpectrumAnalyzer::DisplaySpectrum& expected) {
    REQUIRE(actual.count == expected.count);
    for (size_t lane = 0; lane < 4; ++lane)
        for (size_t bin = 0; bin < actual.count; ++bin) {
            CATCH_CAPTURE(lane, bin);
            REQUIRE(actual.points[lane][bin].x == expected.points[lane][bin].x);
            REQUIRE(actual.points[lane][bin].y == expected.points[lane][bin].y);
        }
}

}  // namespace

TEST_CASE("Fourier latches mid-frame controls at the next frame boundary") {
    const auto control = GENERATE("length", "hop", "window", "time smoothing",
        "frequency smoothing", "frequency scale", "magnitude scale", "bounds and slope");
    // Just after frame start, transform work, and partially emitted output.
    const size_t phase = GENERATE(1u, 256u, 511u);
    CATCH_CAPTURE(control, phase);
    rack::Context context;
    rack::contextSet(&context);
    context.engine = new rack::engine::Engine;
    context.engine->setSampleRate(48000.f);
    SpectrumAnalyzer changed, boundary, unchanged;
    for (auto* module : {&changed, &boundary, &unchanged}) configure_fourier(*module);
    rack::engine::Module::ProcessArgs args = {};
    args.sampleRate = 48000.f;
    args.sampleTime = 1.f / args.sampleRate;
    const size_t old_hop = changed.get_hop_length();
    REQUIRE(old_hop == 512);
    const auto change = [control](SpectrumAnalyzer& module) {
        const std::string name(control);
        if (name == "length") module.set_window_length(2048);
        else if (name == "hop") module.set_hop_length(768);
        else if (name == "window")
            module.set_window_function(Fourier::Window::Function::Hann);
        else if (name == "time smoothing") module.set_time_smoothing(0.7f);
        else if (name == "frequency smoothing")
            module.set_frequency_smoothing(FrequencySmoothing::_1_1);
        else if (name == "frequency scale")
            module.set_frequency_scale(FrequencyScale::Logarithmic);
        else if (name == "magnitude scale")
            module.set_magnitude_scale(MagnitudeScale::Logarithmic120dB);
        else {
            module.set_low_frequency(100.f);
            module.set_high_frequency(10000.f);
            module.set_slope(3.f);
        }
    };
    size_t sample = 0;
    for (; sample < 3 * old_hop + phase; ++sample)
        for (auto* module : {&changed, &boundary, &unchanged}) drive_fourier(*module, sample, args);
    auto* previous = &changed.consume_display_spectrum();
    REQUIRE(previous->count == 65);
    change(changed);
    for (size_t i = phase; i < old_hop; ++i, ++sample) {
        for (auto* module : {&changed, &boundary, &unchanged}) drive_fourier(*module, sample, args);
        const auto* current = &changed.consume_display_spectrum();
        REQUIRE((current != previous) == (i + 1 == old_hop));
        previous = current;
    }
    require_same_curve(*previous, boundary.consume_display_spectrum());
    require_same_curve(*previous, unchanged.consume_display_spectrum());
    change(boundary);
    const size_t new_hop = changed.get_hop_length();
    for (size_t frame = 0; frame < 2; ++frame) {
        for (size_t i = 0; i < new_hop; ++i, ++sample) {
            for (auto* module : {&changed, &boundary, &unchanged}) drive_fourier(*module, sample, args);
            const auto* current = &changed.consume_display_spectrum();
            REQUIRE((current != previous) == (i + 1 == new_hop));
            previous = current;
        }
        require_same_curve(*previous, boundary.consume_display_spectrum());
        REQUIRE(previous->count == changed.get_window_length() / 2 + 1);
        // A boundary reference alone could miss a control ignored by both modules.
        // Hop adoption is checked by its exact publication deadline above.
        if (std::string(control) != "hop") {
            const auto& old = unchanged.consume_display_spectrum();
            bool differs = previous->count != old.count;
            for (size_t bin = 0; bin < std::min(previous->count, old.count); ++bin)
                differs = differs || previous->points[0][bin].x != old.points[0][bin].x
                    || previous->points[0][bin].y != old.points[0][bin].y;
            REQUIRE(differs);
        }
    }
}

TEST_CASE("Fourier run button freezes capture while finishing and publishing analysis") {
    rack::Context context;
    rack::contextSet(&context);
    context.engine = new rack::engine::Engine;
    context.engine->setSampleRate(48000.f);
    SpectrumAnalyzer module, reference;
    for (auto* item : {&module, &reference}) {
        configure_fourier(*item);
        item->set_time_smoothing(0.7f);
        for (size_t lane = 0; lane < 4; ++lane)
            item->inputs[SpectrumAnalyzer::INPUT_SIGNAL + lane].setVoltage(lane + 1.f);
    }
    rack::engine::Module::ProcessArgs args = {};
    args.sampleRate = 48000.f;
    args.sampleTime = 1.f / args.sampleRate;
    const size_t hop = module.get_hop_length();
    for (size_t i = 0; i < 3 * hop + hop / 2; ++i) {
        module.process(args);
        reference.process(args);
    }
    auto* previous = &module.consume_display_spectrum();
    const float before = previous->points[0][0].y;
    module.params[SpectrumAnalyzer::PARAM_RUN].setValue(1.f);
    for (size_t lane = 0; lane < 4; ++lane)
        module.inputs[SpectrumAnalyzer::INPUT_SIGNAL + lane].setVoltage(9.f - lane);
    // Hold the button across publications: one rising edge must toggle only once.
    for (size_t i = hop / 2; i < 3 * hop; ++i) {
        module.process(args);
        reference.process(args);
        const auto* current = &module.consume_display_spectrum();
        REQUIRE((current != previous) == ((i + 1) % hop == 0));
        if (current != previous) require_same_curve(*current, reference.consume_display_spectrum());
        previous = current;
    }
    REQUIRE(previous->points[0][0].y > before);  // EMA still advances while frozen.
    // Release during the next frame, then resume halfway through that frame.
    module.params[SpectrumAnalyzer::PARAM_RUN].setValue(0.f);
    for (size_t i = 0; i < hop / 2; ++i) {
        module.process(args);
        reference.process(args);
    }
    module.params[SpectrumAnalyzer::PARAM_RUN].setValue(1.f);
    for (size_t lane = 0; lane < 4; ++lane)
        module.inputs[SpectrumAnalyzer::INPUT_SIGNAL + lane].setVoltage(0.f);
    for (size_t i = hop / 2; i < hop; ++i) {
        module.process(args);
        reference.process(args);
        const auto* current = &module.consume_display_spectrum();
        REQUIRE((current != previous) == (i + 1 == hop));
        previous = current;
    }
    require_same_curve(*previous, reference.consume_display_spectrum());
    const auto retained = *previous;
    // More than N zeros were captured after resume; the next frame must decay.
    for (size_t i = 0; i < hop; ++i) {
        module.process(args);
        const auto* current = &module.consume_display_spectrum();
        REQUIRE((current != previous) == (i + 1 == hop));
        previous = current;
    }
    for (size_t lane = 0; lane < 4; ++lane) {
        REQUIRE(previous->points[lane][0].y == Catch::Approx(
            retained.points[lane][0].y * module.get_time_smoothing_alpha()));
        REQUIRE(previous->points[lane][0].y < retained.points[lane][0].y);
    }
}

TEST_CASE("Fourier sample-rate changes discard pending nonzero input and averaging") {
    const size_t phase = GENERATE(1u, 256u, 511u);
    const float rate = GENERATE(44100.f, 96000.f);
    CATCH_CAPTURE(phase, rate);
    rack::Context context;
    rack::contextSet(&context);
    context.engine = new rack::engine::Engine;
    context.engine->setSampleRate(48000.f);
    SpectrumAnalyzer reused;
    configure_fourier(reused);
    reused.is_ac_coupled = true;
    reused.set_time_smoothing(0.7f);
    reused.set_frequency_smoothing(FrequencySmoothing::_1_3);
    rack::engine::Module::ProcessArgs args = {};
    args.sampleRate = 48000.f;
    args.sampleTime = 1.f / args.sampleRate;
    for (size_t i = 0; i < 3 * reused.get_hop_length() + phase; ++i)
        drive_fourier(reused, i, args);
    auto* previous = &reused.consume_display_spectrum();
    REQUIRE(previous->points[0][3].y > 0.f);
    context.engine->setSampleRate(rate);
    reused.onSampleRateChange();
    SpectrumAnalyzer fresh;
    // Preserve the seconds-valued hop and frequency bounds across the callback.
    for (size_t i = 0; i < SpectrumAnalyzer::NUM_PARAMS; ++i)
        fresh.params[i].setValue(reused.params[i].getValue());
    for (size_t lane = 0; lane < 4; ++lane)
        fresh.inputs[SpectrumAnalyzer::INPUT_SIGNAL + lane].channels = 1;
    args.sampleRate = rate;
    args.sampleTime = 1.f / rate;
    REQUIRE(reused.get_sample_rate() == rate);
    const size_t hop = reused.get_hop_length();
    REQUIRE(hop != 512);
    for (size_t frame = 0; frame < 3; ++frame) {
        for (size_t i = 0; i < hop; ++i) {
            for (auto* module : {&reused, &fresh}) {
                for (size_t lane = 0; lane < 4; ++lane)
                    module->inputs[SpectrumAnalyzer::INPUT_SIGNAL + lane].setVoltage(
                        frame == 0 ? 0.f : (lane + 1) * std::sin(0.09f * i));
                module->process(args);
            }
            const auto* current = &reused.consume_display_spectrum();
            REQUIRE((current != previous) == (i + 1 == hop));
            previous = current;
        }
        require_same_curve(*previous, fresh.consume_display_spectrum());
        if (frame == 0)
            for (size_t lane = 0; lane < 4; ++lane)
                for (size_t bin = 0; bin < previous->count; ++bin)
                    REQUIRE(previous->points[lane][bin].y == 0.f);
    }
}

TEST_CASE("Coordinate cache preserves the original mapping through interrupted control changes") {
    Fourier::CachedSpectrumCoordinates<8193> cache;
    Fourier::SpectrumCoordinates settings;
    // Independent pre-cache formula, including silence and the existing K-bin
    // convention. The oracle must not call either new mapping helper.
    const auto original = [](const Fourier::SpectrumCoordinates& c, size_t bin,
            simd::float_4 value) {
        const float nyquist = c.sample_rate / 2.f;
        float x = bin / static_cast<float>(c.bins);
        const float gain = Fourier::decibels2amplitude(c.slope * std::log2(
            x * nyquist / 1000.f + std::numeric_limits<float>::epsilon()));
        const float extent = (c.high_frequency-c.low_frequency) / nyquist;
        x = (x-c.low_frequency/nyquist) / (extent == 0.f ? 1.f : extent);
        if (c.frequency_scale == FrequencyScale::Logarithmic)
            x = std::copysign(std::sqrt(std::abs(x)), x);
        const float maximum = Fourier::decibels2amplitude(12.f) * c.bins;
        std::array<Vec, 4> result;
        for (size_t lane = 0; lane < 4; ++lane) {
            float y = value.s[lane] / maximum * gain;
            if (c.magnitude_scale != MagnitudeScale::Linear) {
                const float range = c.magnitude_scale == MagnitudeScale::Logarithmic60dB ? 72.f : 132.f;
                y = Fourier::amplitude2decibels(y) / range + 1.f;
            }
            result[lane] = Vec(x, y);
        }
        return result;
    };
    for (size_t frame = 0; frame < 36; ++frame) {
        // Change geometry, leave it unchanged, change only magnitude scale,
        // and interrupt before the prefix is fully cached.
        if (frame % 3 == 0) {
            settings.bins = frame % 2 ? 65 : 8193;
            settings.sample_rate = frame % 2 ? 44100.f : 96000.f;
            settings.low_frequency = frame % 2 ? 100.f : 0.f;
            settings.high_frequency = frame % 4 ? 20000.f : settings.low_frequency;
            settings.slope = static_cast<float>(int(frame % 9) - 3);
            settings.frequency_scale = frame % 2 ? FrequencyScale::Linear : FrequencyScale::Logarithmic;
        }
        settings.magnitude_scale = static_cast<MagnitudeScale>(frame % 3);
        cache.configure(settings);
        const size_t count = frame % 4 ? settings.bins : settings.bins/2;
        // Read the final entry first: out-of-order access must not mark holes valid.
        for (size_t i = 0; i <= count; ++i) {
            const size_t bin = i == 0 ? settings.bins-1 : i-1;
            const simd::float_4 value(0.f, 1e-20f, float(bin+1), float(settings.bins)*8.f);
            const auto expected = original(settings, bin, value);
            const auto actual = cache.map(bin, value);
            for (size_t lane = 0; lane < 4; ++lane) {
                // SDK reassociation/reciprocal hoisting can differ by a few ULPs.
                REQUIRE(actual[lane].x == Catch::Approx(expected[lane].x)
                    .epsilon(4*std::numeric_limits<float>::epsilon())
                    .margin(4*std::numeric_limits<float>::epsilon()));
                if (std::isinf(expected[lane].y)) REQUIRE(actual[lane].y == expected[lane].y);
                else REQUIRE(actual[lane].y == Catch::Approx(expected[lane].y)
                    .epsilon(4*std::numeric_limits<float>::epsilon())
                    .margin(4*std::numeric_limits<float>::epsilon()));
            }
        }
    }
}

TEST_CASE("Scaled magnitude retains normal tiny lanes under Rack FPU policy") {
    const auto saved = rack::system::getFpuFlags();
    rack::system::resetFpuFlags();
    for (const float scale : {0.f, 1e-36f, 1e-25f, 1.f, 1e20f}) {
        const rack::simd::float_4 re(scale, -scale, 0.f, scale);
        const rack::simd::float_4 im(scale, 0.f, -scale, -scale/2);
        const auto actual = Fourier::complex_magnitude(std::complex<rack::simd::float_4>(re, im));
        for (size_t lane = 0; lane < 4; ++lane) {
            const double expected = std::hypot(double(re[lane]), double(im[lane]));
            CHECK(std::abs(double(actual[lane])-expected) <= 3e-7*expected);
            const auto scalar = Fourier::complex_magnitude(std::complex<float>(re[lane], im[lane]));
            CHECK(std::abs(double(scalar)-expected) <= 3e-7*expected);
        }
    }
    rack::system::setFpuFlags(saved);
}
