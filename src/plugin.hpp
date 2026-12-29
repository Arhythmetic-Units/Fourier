// The Arhythmetic Units "Fourier" VCVRack plugin.
//
// Copyright 2025 Arhythmetic Units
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

#ifndef ARHYTHMETIC_UNITS_FOURIER_PLUGIN_HPP_
#define ARHYTHMETIC_UNITS_FOURIER_PLUGIN_HPP_

#include <jansson.h>
#include "rack.hpp"
using namespace rack;

/// The global instance of the VCV Rack plug-in.
extern Plugin* plugin_instance;

namespace Fourier {

/// @brief Load the shared display face through Rack's window font cache.
inline std::shared_ptr<rack::window::Font> display_font() {
    return APP->window->loadFont(asset::plugin(plugin_instance, "res/Font/LiberationSans-Bold.ttf"));
}

/// @brief Preserve text widths as NanoVG scales fonts by ascent minus descent.
/// @details Both faces use 2048 units per em. The old span was 1942 units,
/// while Liberation Sans Bold spans 2288.
constexpr float display_font_size(float size) {
    return size * 2288.f / 1942.f;
}

}  // namespace Fourier

// Extensions to the VCV rack framework.
#include "./rack_extensions/graphics.hpp"
#include "./rack_extensions/text_knob.hpp"
#include "./rack_extensions/settings_history.hpp"
#include "./rack_extensions/cached_display.hpp"

// Shared module display and analysis settings.
#include "./structs.hpp"

/// The "Spectre" spectrogram module.
extern Model *modelSpectrogram;
/// The "Fourier" spectrum analyzer module.
extern Model *modelSpectrumAnalyzer;
/// Passive reference panels for the two analyzers.
extern Model* modelFourierManual;
extern Model* modelSpectreManual;

#endif  // ARHYTHMETIC_UNITS_FOURIER_PLUGIN_HPP_
