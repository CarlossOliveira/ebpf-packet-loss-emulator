from pathlib import Path
from mkdocs_gen_files import open as mkdocs_open


PROJECT_ROOT: Path = Path(__file__).resolve().parents[4]

# LICENSE
license_file: Path = PROJECT_ROOT / "LICENSE"

with license_file.open(encoding="utf-8") as f:
    license_text: str = f.read()

with mkdocs_open("LICENSE.md", "w") as fd:
    fd.write(license_text)


# README.md
readme_file: Path = PROJECT_ROOT / "README.md"

with readme_file.open(encoding="utf-8") as f:
    readme: str = f.read()

with mkdocs_open("README.md", "w") as fd:
    content = (
        readme
        .replace('<img src="deployment/github-pages/', '<img src="')
        .replace('href="deployment/github-pages/', 'href="')
        .replace('](deployment/github-pages/', '](')
    )
    fd.write(content)

# conclusions.md
conclusions_file: Path = PROJECT_ROOT / "deployment" / "github-pages" / "conclusions.md"

with conclusions_file.open(encoding="utf-8") as f:
    conclusions: str = f.read()

with mkdocs_open("conclusions.md", "w") as fd:
    content = (
        conclusions
        .replace('../../LICENSE', 'LICENSE.md')
        .replace('<img src="assets/images/buttons/', '<img src="../../assets/images/buttons/')
    )
    fd.write(content)
