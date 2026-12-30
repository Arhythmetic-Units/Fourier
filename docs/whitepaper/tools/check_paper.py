#!/usr/bin/env python3
"""Check the standalone paper directly against retained evidence, without writing."""
import json
import math
from pathlib import Path
import re

from study_paper import generate

ROOT = Path(__file__).resolve().parents[3]
PAPER = ROOT / 'docs/whitepaper'


def check_links(paths):
    for path in paths:
        path = Path(path)
        if {'.build', '.build-legacy', 'build', '__pycache__'} & set(path.parts):
            continue
        source = path.read_text()
        targets = re.findall(r'\]\(([^)]+)\)', source)
        targets += re.findall(r'^\[[^]]+\]:\s+(\S+)', source, re.MULTILINE)
        for target in targets:
            if '://' in target or target.startswith('#'):
                continue
            target = target.split('#')[0]
            if not (path.parent / target).exists():
                raise ValueError(f'Broken local link in {path}: {target}')


def check_study_assets(tex, assets):
    """Compare every marked study block with freshly derived TeX."""
    names = ('macros.tex', 'conference-baselines.tex',
             'conference-horizons.tex', 'conference-host.tex')
    for name in names:
        pattern = (re.escape('% BEGIN STUDY ASSET: ' + name + '\n') + '(.*?)' +
                   re.escape('% END STUDY ASSET: ' + name + '\n'))
        matches = re.findall(pattern, tex, re.DOTALL)
        if matches != [assets[name]]:
            raise ValueError(f'Changed, missing, or duplicate study block: {name}')


def check_submission(tex, title, guide):
    """Keep the plain-text arXiv fields synchronized with the preprint."""
    fields = dict(re.findall(r'### (\w+)\n\n```text\n([^\n]+)\n```', guide))
    assert fields['Title'] == title
    assert fields['Authors'] == 'Christian Kauten (Arhythmetic Units)'
    assert all(value.isascii() for value in fields.values())
    abstract = tex.split(r'\begin{abstract}')[1].split(r'\end{abstract}')[0]
    abstract = abstract.replace(r'\noindent', '')
    values = dict(re.findall(r'\\newcommand\{(\\Study\w+)\}\{([\d.]+)\}', tex))
    abstract = re.sub(r'\\Study\w+(?:\{\})?', lambda m: values[m[0].removesuffix('{}')], abstract)
    abstract = abstract.replace(r'\,$\mu$s', ' microseconds').replace(r'\,', ' ').replace(r'\%', '%')
    assert fields['Abstract'] == ' '.join(abstract.split())
    assert len(fields['Abstract']) <= 1920 and '\\' not in fields['Abstract']
    for kind in ('figure', 'table'):
        count = tex.count(r'\begin{' + kind + '}')
        assert f'{count} {kind}s' in fields['Comments']
    assert fields['Comments'].split()[-1] in tex


def main():
    tex = (PAPER / 'fourier.tex').read_text()
    check_study_assets(tex, generate())

    keys = re.findall(r'\\bibitem\{([^}]+)\}', tex)
    assert len(keys) == len(set(keys))
    citations = {key for group in re.findall(r'\\cite\{([^}]+)\}', tex) for key in group.split(',')}
    assert citations == set(keys), (citations - set(keys), set(keys) - citations)
    labels = re.findall(r'\\label\{([^}]+)\}', tex)
    # Listings define their labels in the environment option list.
    labels += re.findall(r'\blabel=\{([^}]+)\}', tex)
    assert len(labels) == len(set(labels))
    for label in re.findall(r'\\(?:eqref|ref)\{([^}]+)\}', tex):
        assert label in labels, label

    check_links([ROOT / 'README.md', ROOT / 'CONTRIBUTING.md', *PAPER.rglob('*.md')])

    # Check the elementary balanced-quota identities independently of the FFT.
    for work in range(1,257):
        for horizon in range(1,129):
            quotas = [(s*work)//horizon - ((s-1)*work)//horizon for s in range(1,horizon+1)]
            assert sum(quotas) == work and quotas[-1] > 0
            assert max(quotas) == math.ceil(work/horizon)

    title = 'CoopFFT: Bounded-Work Scheduling for FFT-Based Spectral Analysis in Real-Time Audio'
    check_submission(tex, title, (PAPER / 'arxiv.md').read_text())
    assert f'pdftitle={{{title}}}' in tex
    printed_title = re.search(r'\\title\{\\textbf\{(.*?)\}\}', tex, re.DOTALL).group(1)
    assert ' '.join(printed_title.replace(r'\\', ' ').split()) == title
    assert f'  title: "{title}"' in (ROOT / 'CITATION.cff').read_text()
    assert title in (PAPER / 'CITATION.bib').read_text().replace('{', '').replace('}', '')
    for path in [ROOT / 'README.md', PAPER / 'README.md']:
        assert title in ' '.join(path.read_text().split()), path
    doi = '10.48550/arXiv.2612.45562'
    url = 'https://arxiv.org/abs/2612.45562'
    preferred = (ROOT / 'CITATION.cff').read_text().split('preferred-citation:')[1]
    assert f'doi: "{doi}"' in preferred and f'url: "{url}"' in preferred
    bib = (PAPER / 'CITATION.bib').read_text()
    assert doi in bib and url in bib and 'eess.SP' in bib
    assert bib in (ROOT / 'README.md').read_text()
    zenodo = json.loads((ROOT / '.zenodo.json').read_text())
    assert any(item['identifier'] == doi and item['relation'] == 'isDocumentedBy'
               for item in zenodo['related_identifiers'])
    assert 'kauten2026fourier' in bib
    for module in ('fourier', 'spectre'):
        reading = ROOT / f'docs/manual-{module}/sections/further-reading.tex'
        assert url in reading.read_text(), reading
    assert r'\date{December 28, 2026}' in tex
    assert r'\fancyhead[R]{\small Preprint}' in tex
    assert 'pdfsubject={Conference-length preprint on distributing FFT-based analysis across audio samples}' in tex
    assert 'manuscript version' not in tex.lower()
    version = json.loads((ROOT / 'plugin.json').read_text())['version']
    assert f'version: "{version}"' in (ROOT / 'CITATION.cff').read_text()
    for path in [ROOT / 'README.md', PAPER / 'README.md']:
        assert 'Release v2.3.3' in path.read_text(), path
        assert 'manuscript version 6' in path.read_text(), path
        assert f'{url}v1' in path.read_text(), path
    assert r'\documentclass[10pt,letterpaper,twocolumn]{article}' in tex
    assert r'\appendix' not in tex
    assert not re.search(r'\\(?:input|include|includegraphics)\s*(?:\[.*?\])?\{', tex)
    assert set(PAPER.glob('*.tex')) == {PAPER / 'fourier.tex'}

    # Check the conference paper's worked example and its block bound.
    work, horizon = 2048 + 1024 * 11 + 2 * 2049, 1024
    quotas = [(s * work) // horizon - ((s - 1) * work) // horizon
              for s in range(1, horizon + 1)]
    assert work == 17410 and quotas.count(17) == 1022 and quotas.count(18) == 2
    assert max(sum((quotas * 2)[s:s + 64]) for s in range(horizon)) == 1089
    for value in ('W=17410', '1022 calls', '1089'):
        assert value in tex, value
    print('Passed: two-column conference source, supplement exclusion, and worked scheduling example.')

    # The active manuscript has one canonical source, like the RackNES paper.
    for folder in ('sections', 'figures', 'tables'):
        assert not (PAPER / folder).exists(), f'Duplicate manuscript source folder: {folder}'
    print(f'Passed: {len(keys)} references, local links, current evidence, metadata, '
          '32768 balanced schedules, and standalone source integrity.')


if __name__ == '__main__':
    main()
