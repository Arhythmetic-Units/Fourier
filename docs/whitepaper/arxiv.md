# CoopFFT arXiv Submission

Use the [new submission form](https://arxiv.org/submit) for the first deposit
of this paper. Manuscript 6 is the internal revision. The first public
arXiv deposit starts at v1.

## Upload

Upload only `fourier-arxiv-source.tar.gz`. Choose `fourier.tex` as the main
file and pdfLaTeX as the compiler if prompted. All plots, tables and references
are inline. Keep the local PDF for comparison and this guide for data entry.
From the repository root, `make -C docs/whitepaper arxiv` builds the PDF and
source archive in `docs/whitepaper/.build/`.

## Submission Fields

Use **eess.SP (Signal Processing)** as the primary category. The paper studies
transform scheduling and spectral analysis. No cross-list is necessary.
Select the author submission option when submitting as Christian Kauten.
Confirm the account ORCID matches [0000-0002-5703-4696](https://orcid.org/0000-0002-5703-4696).

### Title

```text
CoopFFT: Bounded-Work Scheduling for FFT-Based Spectral Analysis in Real-Time Audio
```

### Authors

```text
Christian Kauten (Arhythmetic Units)
```

### Abstract

```text
Real-time audio systems must complete their work within strict timing constraints. Spectrum analyzers can complicate this requirement by concentrating substantial computation into occasional processing blocks, even when their average computational cost is low. We present CoopFFT, a cooperative approach to spectral analysis that distributes computation across successive audio samples. By making the fast Fourier transform resumable and extending the same scheduling strategy to the surrounding analysis pipeline, CoopFFT allows spectral analysis to progress incrementally alongside audio processing. We evaluate this approach in two visualizers for the VCV Rack modular synthesizer. Our results demonstrate that distributing computation can substantially reduce processing bursts at the expense of additional computational overhead and display latency. We examine this trade-off and identify the conditions under which cooperative scheduling offers a practical advantage over conventional batch processing.
```

### Comments

```text
8 pages, 4 figures, 4 tables. Experimental evidence and measured source available at https://github.com/Arhythmetic-Units/Fourier/tree/1f8b03488f678725fb7085f7b96e2dd1abe35daf/docs/whitepaper/data/study-014
```

### Other Fields

Leave journal reference, DOI, report number, MSC and ACM classification
blank. The Zenodo identifier in the project metadata belongs to the software.

## Final Author Review

1.  Review the [license choices](https://info.arxiv.org/help/license/index.html).
    The arXiv perpetual, non-exclusive license is an option if you only want
    to grant arXiv distribution rights. Confirm your selection before submission.
2.  Verify the author, affiliation, email, disclosure of AI assistance, and
    any applicable funding or institutional acknowledgments.
3.  Compare the arXiv preview with the local eight-page PDF. Check the title,
    equations (5)-(7), Figures 2-4, Table 4, and the 14 references. Check that
    the abstract matches the manuscript.
4.  After announcement, use the assigned identifier and abstract URL to update
    the paper citation, project documentation, citation checks and research page.

See arXiv's [TeX instructions](https://info.arxiv.org/help/submit_tex.html),
[metadata guide](https://info.arxiv.org/help/prep.html),
[category taxonomy](https://arxiv.org/category_taxonomy) and
[moderation policy](https://info.arxiv.org/help/moderation/index.html).
