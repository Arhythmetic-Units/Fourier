// Passive reference panels for Fourier and Spectre.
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

#include <cmath>
#include "plugin.hpp"
#include "dsp/color_map.hpp"
#include "rack_extensions/panel.hpp"

namespace Fourier {

/// A cable-free Rack module. All illustrations live in the panel cache.
struct Manual : rack::engine::Module {
    Manual() { config(0, 0, 0); }
};

/// @brief Static line art in Rack pixels, drawn only during a cache refresh.
struct Guide {
    NVGcontext* vg;
    const bool spectre;
    const NVGcolor ink, muted, rule, accent;
    const NVGcolor screen = nvgRGB(8, 9, 11);
    const NVGcolor white = nvgRGB(242, 242, 242);
    const NVGcolor green = nvgRGB(80, 224, 99);

    Guide(NVGcontext* vg, PanelKind kind, bool dark) :
        vg(vg), spectre(kind == PanelKind::SPECTRE),
        ink(dark ? nvgRGB(240, 240, 240) : nvgRGB(28, 28, 28)),
        muted(dark ? nvgRGB(190, 190, 190) : nvgRGB(82, 82, 82)),
        rule(rack::color::alpha(ink, 0.35f)),
        accent(spectre ? (dark ? nvgRGB(206, 166, 255) : nvgRGB(115, 84, 158)) :
            (dark ? nvgRGB(124, 194, 255) : nvgRGB(35, 104, 160))) {}

    /// Center a label on its baseline.
    void label(float x, float y, const char* text, float size, NVGcolor color) const {
        nvgFillColor(vg, color);
        nvgFontSize(vg, size);
        nvgText(vg, x, y, text, nullptr);
    }

    void line(float x, float y, float u, float v, NVGcolor color, float width = 1.f) const {
        nvgBeginPath(vg);
        nvgMoveTo(vg, x, y);
        nvgLineTo(vg, u, v);
        nvgStrokeWidth(vg, width);
        nvgStrokeColor(vg, color);
        nvgStroke(vg);
    }

    void disc(float x, float y, float radius, NVGcolor color) const {
        nvgBeginPath(vg);
        nvgCircle(vg, x, y, radius);
        nvgFillColor(vg, color);
        nvgFill(vg);
    }

    /// The input jack, gain pointer and connecting strip repeat per channel.
    void input(float x, float y, float spacing, NVGcolor color) const {
        line(x, y, x, y + spacing, color, 3);
        disc(x, y, 5, white);
        disc(x, y, 3, screen);
        disc(x, y + spacing, 5, white);
        disc(x, y + spacing, 4, screen);
        line(x, y + spacing, x - 3, y + spacing - 2, white);
    }

    /// Compare ideal waveforms with their harmonic amplitudes.
    void waveform(float y, int shape, const char* name) const {
        label(482, y, name, 10, ink);
        line(443, y + 17, 477, y + 17, rule);
        line(487, y + 25, 523, y + 25, rule);
        for (int i = 0; i < 32; ++i) {
            const auto sample = [shape](int i) {
                if (shape == 0) return std::sin(i * M_PI / 8.);
                if (shape == 1) return (i % 16) / 8. - 1.;
                return i % 16 < 8 ? 1. : -1.;
            };
            line(444 + i, y + 17 - 7 * sample(i), 445 + i, y + 17 - 7 * sample(i + 1), accent);
        }
        for (int k = 1; k <= 7; ++k) {
            if (k > 1 && (shape == 0 || (shape == 2 && k % 2 == 0))) continue;
            const float x = 483 + k * 5;
            line(x, y + 25, x, y + 25 - 19.f / k, ink, 2);
        }
    }

    /// Fourier uses a linear example so equal spacing identifies harmonics.
    void spectrum() const {
        const NVGcolor colors[] = {nvgRGB(255, 65, 65), nvgRGB(60, 241, 82),
            nvgRGB(77, 124, 255), nvgRGB(255, 232, 50)};
        label(57, 55, "INPUTS", 12, accent);
        for (int i = 0; i < 4; ++i) {
            input(120, 59 + 33 * i, 15, colors[i]);
            disc(24 + 22 * i, 70, 7, screen);
            disc(24 + 22 * i, 70, 5, colors[i]);
            disc(24 + 22 * i, 70, 3, screen);
        }
        label(57, 94, "One trace per jack", 11, ink);
        label(57, 108, "Voices sum at", 11, muted);
        label(57, 120, "each input", 11, muted);
        label(57, 143, "GAIN", 11, accent);
        label(57, 157, "Mute to +12 dB", 11, ink);
        label(57, 181, "RUN", 11, accent);
        label(57, 195, "Pause capture", 11, ink);
        label(57, 207, "to try windows", 11, ink);
        line(98, 191, 112, 191, accent);
        disc(120, 191, 6, white);
        label(146, 59, "dB", 10, white);
        label(413, 178, "Hz", 10, white);
        for (int i = 0; i < 5; ++i)
            line(140, 69 + 24 * i, 418, 69 + 24 * i, nvgRGB(50, 50, 50), 0.7f);
        const char* harmonics[] = {"f", "2f", "3f", "4f"};
        for (int i = 0; i < 10; ++i) {
            const float x = 161 + 27 * i;
            const float y = 73 + 9 * i;
            const auto color = i < 4 ? colors[i] : nvgRGB(147, 147, 147);
            if (i < 4) label(x, y - 6, harmonics[i], 10, color);
            nvgBeginPath(vg);
            nvgMoveTo(vg, x - 11, 165);
            nvgBezierTo(vg, x - 2, 165, x - 5, y, x, y);
            nvgBezierTo(vg, x + 5, y, x + 2, 165, x + 11, 165);
            nvgStrokeColor(vg, color);
            nvgStrokeWidth(vg, 1.5f);
            nvgStroke(vg);
        }
        label(347, 63, "HARMONICS", 12, white);
        label(347, 83, "Equal spacing on", 11, white);
        label(347, 96, "a linear Hz axis", 11, white);
        waveform(54, 0, "SINE");
        waveform(110, 1, "SAW");
        waveform(166, 2, "SQUARE");
        label(482, 207, "Odd harmonics", 10, muted);
    }

    /// Use Spectre's actual default palette for the scale and example bands.
    static NVGcolor magma(float level) {
        const auto c = ColorMap::magma(level);
        return nvgRGBf(c.r, c.g, c.b);
    }

    /// A later sweep, with older columns still visible beyond the scan line.
    void history() const {
        input(126, 59, 18, white);
        label(56, 52, "INPUT", 12, accent);
        label(56, 67, "Voices sum", 11, ink);
        label(56, 80, "Gain starts at +6 dB", 10, muted);
        label(56, 101, "COLOR RANGE", 11, accent);
        label(56, 116, "Raise Ceiling to", 11, ink);
        label(56, 128, "separate peaks", 11, ink);
        label(56, 148, "Lower Floor for", 11, ink);
        label(56, 160, "quieter tails", 11, ink);
        label(56, 183, "RUN", 11, accent);
        label(56, 197, "Freeze history", 11, ink);
        label(56, 209, "to adjust color", 11, ink);
        disc(126, 194, 7, white);
        line(99, 194, 116, 194, accent);
        label(126, 97, "Magma", 8, white);
        label(126, 107, "dB", 8, white);
        for (int i = 0; i <= 52; ++i)
            line(122, 166 - i, 130, 166 - i, magma(i / 52.f), 1.5f);
        line(132, 114, 138, 114, white, 3);
        line(114, 166, 120, 166, white, 3);
        line(148, 53, 148, 169, white, 0.7f);
        label(161, 62, "Hz", 10, white);
        label(252, 61, "NEWEST", 10, white);
        label(310, 61, "OLDEST", 10, white);
        for (int i = 0; i < 256; ++i) {
            const float x = 158 + i;
            const float t = (i + 132) % 256 / 256.f;
            const float pitch = 12 + 9 * t + 4 * std::sin(t * 14);
            for (int k = 1; k <= 4; ++k) {
                const float y = 168 - k * pitch;
                const float level = 1.f - 0.13f * k + 0.12f * std::sin(t * 36);
                line(x, y - 4, x, y + 4, magma(level * 0.22f), 1.3f);
                line(x, y - 2, x, y + 2, magma(level * 0.55f), 1.3f);
                line(x, y - 1, x, y + 1, magma(level), 1.3f);
            }
        }
        line(282, 52, 282, 170, white, 1.5f);
        line(160, 176, 411, 176, white);
        line(406, 173, 411, 176, white);
        line(406, 179, 411, 176, white);
        label(482, 53, "SCAN", 12, accent);
        label(482, 69, "Read to the right,", 11, ink);
        label(482, 82, "then wrap left", 11, ink);
        label(482, 105, "512 COLUMNS", 11, accent);
        label(482, 120, "10.92 s at 48 kHz", 11, ink);
        label(482, 145, "FFT / HOP", 11, accent);
        label(482, 160, "2048 / 1024", 11, ink);
        label(482, 172, "samples", 11, muted);
        label(482, 197, "Color shows", 11, ink);
        label(482, 209, "magnitude", 11, ink);
    }

    /// Connect each group of screen labels to its explanation below the display.
    void section(int index, float start, float end, float bend, const char* title,
                 const char* first, const char* second, const char* third) const {
        const float x = 60 + 105 * index;
        const float mid = (start + end) / 2;
        line(start, 202, end, 202, green, 0.8f);
        line(mid, 203, mid, bend, accent);
        line(mid, bend, x, bend, accent);
        line(x, bend, x, 243, accent);
        disc(x, 243, 2, accent);
        label(x, 260, title, 12, accent);
        label(x, 309, first, 11, ink);
        label(x, 323, second, 11, ink);
        label(x, 337, third, 11, ink);
        if (index) line(x - 52, 256, x - 52, 343, rule, 0.7f);
    }

    /// The bottom strip follows each analyzer's own control order.
    void controls() const {
        const char* fourier_labels[] = {"WINDOW", "LENGTH", "HOP", "FREQ", "Y SCALE",
            "AVERAGE", "SMOOTH", "LO", "HI", "SLOPE"};
        const char* spectre_labels[] = {"WINDOW", "FREQ SCALE", "AVERAGE", "SMOOTH",
            "LO FREQ", "HI FREQ", "SLOPE"};
        const float fourier_x[] = {149, 181, 207, 232, 261, 296, 331, 359, 380, 408};
        if (spectre) {
            for (int i = 0; i < 7; ++i) label(164 + 40 * i, 197, spectre_labels[i], 7, green);
        } else {
            for (int i = 0; i < 10; ++i) label(fourier_x[i], 197, fourier_labels[i], 7, green);
        }
        section(0, 136, spectre ? 182 : 161, 219, "WINDOW",
            "Hann for detail", "Flattop for", "steady tone levels");
        if (spectre) {
            section(1, 186, 222, 228, "FREQ SCALE", "Linear spaces Hz",
                "Log spaces", "octaves evenly");
            section(2, 226, 262, 237, "AVERAGE", "Blend frames", "over time", "0 to 2500 ms");
            section(3, 266, 302, 228, "SMOOTH", "Blend nearby", "frequencies", "in octave bands");
        } else {
            section(1, 164, 218, 228, "LENGTH / HOP", "Longer frames", "resolve closer tones",
                "Hop sets timing");
            section(2, 222, 276, 237, "SCALES", "Linear or log Hz",
                "Y shows percent", "or decibels");
            section(3, 280, 346, 228, "SMOOTHING", "Average over time",
                "Smooth across", "frequency");
        }
        section(4, spectre ? 306 : 350, 423, 219, "VIEW", "LO and HI set limits",
            "Slope tilts levels", "around 1 kHz");
        // Hann window, frame spacing, frequency ticks, smoothing and slope.
        for (int i = 0; i < 64; ++i) {
            const float phase = i * M_PI / 32;
            line(28 + i, 293, 28 + i, 292 - 22 * std::pow(std::sin(phase / 2), 2), accent);
            line(343 + i, 281, 343 + i, 281 - 8 * std::sin(phase) - 5 * std::sin(phase * 7), rule);
            disc(343 + i, 281 - 8 * std::sin(phase), 1, accent);
        }
        const int ticks = spectre ? 165 : 270;
        const int frames = spectre ? 270 : 165;
        for (int i = 0; i < 3; ++i) {
            const int x = frames - 34 + 12 * i;
            line(x, 272 + i * 8, x + 42, 272 + i * 8, accent, 2);
        }
        for (int i = 1; i <= 10; ++i) {
            const float x = ticks - 32 + 64 * std::log10(i);
            line(x, 272, x, 290, accent);
        }
        line(448, 282, 512, 282, rule);
        line(448, 293, 512, 270, accent, 2);
        line(480, 270, 480, 293, muted);
    }
};

/// The enclosing Panel owns theme, zoom and context invalidation.
struct ManualArtwork : rack::widget::Widget {
    PanelKind kind;

    explicit ManualArtwork(PanelKind kind) : kind(kind) {
        box.size = rack::math::Vec(36 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT);
    }

    void draw(const DrawArgs& args) override {
        const auto font = display_font();
        if (!font) return;
        auto vg = args.vg;
        nvgSave(vg);
        nvgFontFaceId(vg, font->handle);
        nvgTextAlign(vg, NVG_ALIGN_CENTER | NVG_ALIGN_BASELINE);
        const Guide guide(vg, kind, rack::settings::preferDarkPanels);
        guide.label(270, 29, "MANUAL", 14, guide.accent);
        guide.line(15, 25, 229, 25, guide.rule);
        guide.line(311, 25, 525, 25, guide.rule);
        nvgBeginPath(vg);
        nvgRoundedRect(vg, 109, 40, 322, 172, 4);
        nvgFillColor(vg, guide.screen);
        nvgFill(vg);
        if (guide.spectre) guide.history();
        else guide.spectrum();
        guide.controls();
        guide.line(15, 355, 525, 355, guide.rule);
        nvgRestore(vg);
    }
};

/// Live modules and browser thumbnails use identical static artwork.
template<PanelKind Kind>
struct ManualWidget : rack::app::ModuleWidget {
    explicit ManualWidget(Manual* module) {
        setModule(module);
        setPanel(new Panel(Kind, new ManualArtwork(Kind)));
        for (float x : {RACK_GRID_WIDTH, box.size.x - 2 * RACK_GRID_WIDTH})
            for (float y : {0.f, RACK_GRID_HEIGHT - RACK_GRID_WIDTH})
                addChild(createWidget<ThemedScrew>(Vec(x, y)));
    }
};

}  // namespace Fourier

Model* modelFourierManual = createModel<Fourier::Manual,
    Fourier::ManualWidget<Fourier::PanelKind::FOURIER>>("FourierManual");
Model* modelSpectreManual = createModel<Fourier::Manual,
    Fourier::ManualWidget<Fourier::PanelKind::SPECTRE>>("SpectreManual");
