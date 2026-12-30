# CoopFFT: Bounded-Work Scheduling For FFT-Based Spectral Analysis In Real-Time Audio

A two-column conference-style preprint by Christian Kauten
(Arhythmetic Units), release v2.3.3 (manuscript version 6), dated
December 28, 2026. It explains how to distribute FFT-based analysis across sample
calls and evaluates the tradeoff between processing bursts, total work, and
result age.
The [arXiv preprint](https://arxiv.org/abs/2612.45562) has not been peer
reviewed by a venue.

The approach is called **CoopFFT** (Cooperative Fast Fourier Transform): a
resumable FFT and surrounding analysis pipeline that advance under per-call
work quotas. In comparisons, **CoopFFT scheduled** spreads that work across
sample calls; **CoopFFT batch** runs the same implementation at the frame
endpoint. The name applies independently of VCV Rack. The retained benchmark
identifiers, including `core-matched-{batch,distributed}-{float,double}`, keep
their original names for reproducibility.

See also the [CoopFFT research page](https://arhythmetic-units.com/research/coopfft/).

## Read And Build

[fourier.tex](fourier.tex) is the complete, canonical manuscript. Like the
[RackNES paper](https://github.com/Arhythmetic-Units/RackNES/tree/master/whitepaper), it
contains its prose, typography, figures, tables, and bibliography in one file.
Open it directly in the Codex LaTeX editor for editing and PDF preview.

For a command-line build, install `latexmk`, `pdflatex`, and the packages in the
preamble, then run from the repository root:

```shell
make -C docs/whitepaper
```

The result is `docs/whitepaper/.build/paper.pdf`. Typesetting uses only
`fourier.tex`; it does not require Python, derived assets, or benchmark tools.
Successful builds remove auxiliary files. Failed builds retain diagnostics.

To share the standalone source:

```shell
make -C docs/whitepaper source
```

Extract `.build/fourier-arxiv-source.tar.gz` into an empty directory and run
`latexmk -pdf -pdflatex='pdflatex -no-shell-escape %O %S' fourier.tex`.
Use `make -C docs/whitepaper arxiv` from the repository root for a checked
export. The [submission guide](arxiv.md) includes the upload instructions,
copy-ready fields for eess.SP, and the author review checklist.
Neither target publishes or submits it. `clean` removes the PDF, source archive,
and derived study assets while preserving measured evidence.

## Evidence And Maintenance

Maintain the paper in `fourier.tex`. The [source notes](sources.md) and
[study evidence guide](data/study-014/README.md) document its references,
measurements, identities, aggregation, and limitations. The
[benchmark workflow](benchmarks/README.md) and [validation tools](tools/README.md)
remain separate from typesetting.

From the repository root, verify references, links, metadata, scheduling
examples, and the embedded study results with:

```shell
make -C docs/whitepaper check
```

The check independently derives results in memory and compares the four marked
study blocks in `fourier.tex` exactly. It writes no generated assets and never
edits the manuscript or collects timings. If measured results change, regenerate
with `make -C docs/whitepaper generate` and update those marked blocks from
the corresponding generated files in ignored `.build/paper-study/`. All
cell/process/session CSVs remain available beside the generated tables.

The [deprecated archive](https://github.com/Arhythmetic-Units/Fourier/blob/1f8b03488f678725fb7085f7b96e2dd1abe35daf/docs/latex/deprecated/whitepaper/README.md) preserves the
extended report, appendices, older experiments, and reproduction tools with
its own build and checks. They are excluded from the conference source archive.
The [housekeeping specification](../../specs/archive/017-whitepaper-housekeeping.md)
records content and rendering equivalence.

## Cite

[CITATION.bib](CITATION.bib), [CITATION.cff](../../CITATION.cff), and the
[project README](../../README.md#citation) identify
*CoopFFT: Bounded-Work Scheduling for FFT-Based Spectral Analysis in Real-Time Audio*,
[DOI 10.48550/arXiv.2612.45562](https://doi.org/10.48550/arXiv.2612.45562).
Release v2.3.3 contains manuscript version 6, deposited as
[arXiv v1](https://arxiv.org/abs/2612.45562v1). Source and artwork terms remain in
[LICENSING.md](../../LICENSING.md).
