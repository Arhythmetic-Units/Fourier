// Shared Rack controls for spectral analysis.
//
// Copyright 2026 Arhythmetic Units
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
//

#ifndef ARHYTHMETIC_UNITS_FOURIER_RACK_EXTENSIONS_ANALYSIS_CONTROLS_HPP_
#define ARHYTHMETIC_UNITS_FOURIER_RACK_EXTENSIONS_ANALYSIS_CONTROLS_HPP_

#include <atomic>
#include <cmath>
#include <rack.hpp>
#include "../dsp/dc_blocker.hpp"
#include "../dsp/eurorack.hpp"
#include "../dsp/spectrum_analysis.hpp"
#include "../structs.hpp"

namespace Fourier {

static_assert(ATOMIC_BOOL_LOCK_FREE == 2, "Run state must be lock-free");

/// @brief Sum and normalize voices, keeping the DC blocker warm in bypass.
inline float input_sample(rack::engine::Input& input, DCBlocker<double>& blocker, bool ac) {
    const float signal = Eurorack::fromAC(input.getVoltageSum());
    const double filtered = blocker.process(signal);
    return ac ? static_cast<float>(filtered) : signal;
}

/// @brief Update Rack bounds without expanding a user's existing frequency range.
inline void update_frequency_bounds(rack::engine::ParamQuantity* low,
                                    rack::engine::ParamQuantity* high, float rate) {
    const float nyquist = rate / 2.f;
    low->maxValue = high->maxValue = high->defaultValue = nyquist;
    for (auto quantity : {low, high}) {
        auto* param = quantity->getParam();
        param->setValue(std::fmin(param->getValue(), nyquist));
    }
}

/// @brief Latch common analysis controls once at the start of a hop.
template<typename Module>
SpectrumSettings frame_settings(Module& module, size_t length) {
    SpectrumSettings settings;
    settings.length = length;
    settings.hop = module.get_hop_length();
    settings.window = module.get_window_function();
    settings.sample_rate = module.get_sample_rate();
    const auto smoothing = module.get_frequency_smoothing();
    settings.octave = smoothing == FrequencySmoothing::None ? 0.f : to_float(smoothing);
    settings.alpha = module.get_time_smoothing_alpha();
    return settings;
}

}  // namespace Fourier
#endif  // ARHYTHMETIC_UNITS_FOURIER_RACK_EXTENSIONS_ANALYSIS_CONTROLS_HPP_
