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
An audio spectrum analyzer can have a low average cost yet consume most of a processing block when several transforms coincide. We present CoopFFT, a resumable radix-2 fast Fourier transform (FFT) and a schedule for windowing, spectrum reconstruction, smoothing, and display output on the audio thread. We assign integer credits to analysis operations. For a fixed schedule, the allocation to any contiguous block differs from its proportional share by less than one credit. A frame is published on the last sample call of its hop. We evaluate two VCV Rack visualizers in two sessions on one Apple M1 Pro. We measure bursts by the median of the longest block times in successive complete hops. For a 4096-point scalar FFT, scheduling the same implementation reduces this peak from 52.2 to 6.67 microseconds while increasing instrumented time per sample by 18%. With four aligned analyzers on one engine thread, the peak falls from 890 microseconds for vDSP batch processing to 201 microseconds for CoopFFT, with 33% more time per sample and about 30 ms of additional publication delay. At 16384 points with four channels and a 5 ms hop, a hybrid that schedules work around an intact vDSP transform has lower cost and peak time than CoopFFT. Smaller typical bursts did not consistently reduce synthetic deadline misses.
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
    equations (5)-(7), Figures 2-4, Table 4, and the 14 references. Check the
    abstract preview for the microsecond units and percentages.
4.  After announcement, use the assigned identifier and abstract URL to update
    the paper citation, project documentation, citation checks and research page.

See arXiv's [TeX instructions](https://info.arxiv.org/help/submit_tex.html),
[metadata guide](https://info.arxiv.org/help/prep.html),
[category taxonomy](https://arxiv.org/category_taxonomy) and
[moderation policy](https://info.arxiv.org/help/moderation/index.html).
