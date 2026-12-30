# CoopFFT arXiv Submission

Manuscript version 6 was submitted on December 28, 2026 as
[arXiv:2612.45562v1](https://arxiv.org/abs/2612.45562v1). For revisions,
replace the existing paper in [your arXiv account](https://arxiv.org/user).
Use the [unversioned link](https://arxiv.org/abs/2612.45562) for citations.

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
Real-time spectral analysis requires balancing computational efficiency, processing latency, and the distribution of computational work over time. Conventional implementations of the fast Fourier transform (FFT) concentrate computation at frame boundaries, potentially producing substantial processing bursts despite low average computational cost. We present CoopFFT, a cooperative scheduling approach to spectral analysis that distributes computation across successive input samples. The method combines a resumable radix-2 FFT with incremental windowing, spectrum reconstruction, and smoothing. We derive an integer scheduling rule that bounds the deviation from proportional work allocation to less than one computational credit over any contiguous block of samples. We evaluate the approach against conventional and hybrid FFT implementations in two real-time audio spectrum visualizers. Our results demonstrate that cooperative scheduling can substantially reduce processing bursts at the expense of additional computational overhead and publication latency. We examine this trade-off and identify the conditions under which cooperative scheduling offers a practical advantage over conventional batch processing.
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
4.  After each revision, verify the citation, documentation, citation checks
    and research page against the new version.

See arXiv's [TeX instructions](https://info.arxiv.org/help/submit_tex.html),
[metadata guide](https://info.arxiv.org/help/prep.html),
[category taxonomy](https://arxiv.org/category_taxonomy) and
[moderation policy](https://info.arxiv.org/help/moderation/index.html).
