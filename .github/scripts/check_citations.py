"""Check the preferred citation and archive links. Run from the repository root."""

import json
import re
from pathlib import Path

import yaml

DOI = "10.5281/zenodo.25516967"
ARXIV = "2612.45562"
PAPER_DOI = f"10.48550/arXiv.{ARXIV}"
BIB = Path("docs/whitepaper/CITATION.bib")
ORCID = "0000-0002-5703-4696"


def check(condition, message):
    if not condition:
        raise SystemExit(message)


def read(path):
    return Path(path).read_text(encoding="utf-8")


cff = yaml.safe_load(read("CITATION.cff"))
zenodo = json.loads(read(".zenodo.json"))
preferred = cff["preferred-citation"]
readme = read("README.md")
citation = readme.split("## Citation\n", 1)[1].split("\n## ", 1)[0]
bib = read(BIB).strip()

check(cff["title"] == zenodo["title"], "Software titles differ")
check(cff["authors"] == preferred["authors"], "Check preferred author credits")
creators = []
for author in cff["authors"]:
    creator = {
        "name": author["family-names"] + ", " + author["given-names"],
        "affiliation": author["affiliation"],
    }
    if "orcid" in author:
        creator["orcid"] = author["orcid"].removeprefix("https://orcid.org/")
    creators.append(creator)
check(creators == zenodo["creators"], "Check Zenodo authors, affiliations and ORCIDs")
check(creators[0].get("orcid") == ORCID, "Unexpected primary ORCID")

check(any(item["type"] == "doi" and item["value"] == DOI
          for item in cff["identifiers"]), "Missing Zenodo concept DOI")
check(f"[zenodo]: https://doi.org/{DOI}\n" in readme, "Wrong archive link")
check(f"[zenodo-badge]: https://zenodo.org/badge/DOI/{DOI}.svg\n" in readme
      and "[![Software DOI][zenodo-badge]][zenodo]" in readme, "Check DOI badge")
check("[Zenodo software archive][zenodo]" in citation, "Missing archive in Citation")
check(bib in citation and str(BIB) in citation, "Update README and BibTeX together")

# These project entries use brace-delimited, single-line BibTeX fields.
fields = dict(re.findall(r"^\s*(\w+)\s*=\s*\{(.+)\},?\s*$", bib, re.M))
fields = {key.lower(): value for key, value in fields.items()}
title = fields["title"].replace("{", "").replace("}", "")
check(title == preferred["title"], "Preferred title differs from BibTeX")
check(fields["year"] == str(preferred["year"]), "Citation years differ")
check(fields["url"] == preferred["url"], "Preferred URLs differ")
check(f"[arxiv]: {preferred['url']}" in readme
      and preferred["url"] == f"https://arxiv.org/abs/{ARXIV}",
      "Check the preprint link in README")
authors = " and ".join(person["name"] for person in creators)
check(fields["author"].replace(r"{\'i}", "í") == authors, "Check preprint authors")
check(preferred["type"] == "article" and bib.startswith("@misc{"),
      "Check the arXiv citation types")
check(preferred["journal"] == fields["howpublished"] == f"arXiv preprint arXiv:{ARXIV}",
      "Check the preprint source")
check(fields["eprint"] == ARXIV and fields["archiveprefix"] == "arXiv"
      and fields["primaryclass"] == "eess.SP", "Check the arXiv metadata")
check(preferred["doi"] == fields["doi"] == PAPER_DOI, "Check the preprint DOI")
check(any(item["relation"] == "isDocumentedBy" and item["identifier"] == PAPER_DOI
          and item["resource_type"] == "publication-preprint"
          for item in zenodo["related_identifiers"]), "Check Zenodo preprint link")

print("Citation metadata and Zenodo links agree.")
