# Fourier Licensing

Fourier and Spectre use separate terms for software, artwork, and the bundled
font. Each license applies to its own material. Existing grants remain in
effect for material previously released under those terms.

## Source Code

The source code in `src/` is copyright © 2025-2026 Arhythmetic Units and
contributors. Individual files retain their authorship and copyright notices.
You may redistribute and modify the code under the
[GNU General Public License](LICENSE), version 3 or (at your option) any later
version (`GPL-3.0-or-later`). This is the software license in
[plugin.json](plugin.json). It covers the DSP, rendering routines, and other
plugin code, including the C++ that draws the panels.

## Visual Assets

Arhythmetic Units licenses its original artwork, copyright © 2025-2026
Arhythmetic Units, under
[Creative Commons Attribution-NonCommercial-NoDerivatives 4.0 International](docs/licenses/CC-BY-NC-ND-4.0.txt)
(`CC-BY-NC-ND-4.0`). This covers the following original visual works.

-   The Fourier and Spectre panel designs, lettering, wordmarks, and the
    Arhythmetic Units logo and icon, including the artwork represented by
    the vector paths in `src/rack_extensions/panel_artwork.hpp` and the
    compositions in `src/rack_extensions/panel.hpp`.
-   Original illustrations and branding in `docs/manual-fourier/` and
    `docs/manual-spectre/`, shared drawings in `docs/latex/figures/`, and
    original illustrations in `docs/whitepaper/fourier.tex`, including
    rendered exports.

The artwork terms apply to the depicted designs regardless of file format.
They impose no additional conditions on GPL code. They do not cover
third-party material, underlying facts, measurements, or analysis methods.
In particular, we claim no exclusive rights in the historical portrait
in `docs/manual-fourier/img/FourierPortrait.png`.

You may share unchanged artwork for noncommercial purposes with attribution
and a link to the license. You may make private noncommercial adaptations.
The [CC license](https://creativecommons.org/licenses/by-nc-nd/4.0/) does
not grant permission to share adaptations or use the artwork commercially.
Applicable exceptions and limitations still apply.

## Music, Recordings, And Demonstrations

You may use the modules in commercial music, performances, and recordings.
Arhythmetic Units also permits you to show its module artwork as it appears
in use in screenshots, videos, livestreams, tutorials, reviews, and
demonstrations, including monetized ones. This additional permission
does not extend to distributing the artwork separately or incorporating
it into another product's interface.

## Trademarks

Arhythmetic Units reserves its trademark rights in its name, logo, and
product marks. You may identify the modules by name. No permission is
granted to imply sponsorship, endorsement, or official affiliation.
For other permissions, contact
[Arhythmetic Units](mailto:arhythmetic.units@gmail.com).

## Bundled Dependencies

[Liberation Sans Bold](res/Font/LiberationSans-Bold.ttf) is distributed
unmodified from Debian's
[fonts-liberation2 2.1.5-1 package](https://deb.debian.org/debian/pool/main/f/fonts-liberation2/fonts-liberation2_2.1.5-1_all.deb).
The [SIL Open Font License 1.1 and copyright notices](docs/licenses/LiberationSans-OFL.txt)
cover the font. The font file's SHA-256 is
`ba0e0dc3f7aca5b0afbc31e800531ee43be3aa79ae35b2ef1f6470a9547765c4`.

The test and benchmark executables use [Catch2](dep/Catch2/README.md) under
the [Boost Software License 1.0](dep/Catch2/LICENSE_1_0.txt). Catch2 is
not linked into the Rack plugin.

Plugin packages include `LICENSE`, this guide, and `docs/licenses/`.
Portable benchmark bundles include `LICENSE` and this guide beside their
tooling. Historical evidence archives retain their original license files.
