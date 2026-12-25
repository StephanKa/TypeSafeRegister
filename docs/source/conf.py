from __future__ import annotations

import os
from pathlib import Path

project = "TypeSafeRegister"
author = "Stephan Ka"
copyright = "2026, Stephan Ka"

extensions = [
    "breathe",
    "sphinx_copybutton",
    "sphinxcontrib.mermaid",
]
templates_path = ["_templates"]
exclude_patterns: list[str] = []
html_theme = "sphinx_rtd_theme"

html_theme_options = {
    "navigation_depth": 4,
    "collapse_navigation": False,
    "sticky_navigation": True,
    "titles_only": False,
}
html_static_path = []

copybutton_prompt_text = r">>> |\.\.\. |\$ "
copybutton_prompt_is_regexp = True

doxygen_xml_dir = os.environ.get("TYPESAFE_REGISTER_DOXYGEN_XML_DIR")
if not doxygen_xml_dir:
    raise RuntimeError(
        "TYPESAFE_REGISTER_DOXYGEN_XML_DIR is required. Build documentation with "
        "the CMake sphinx-docs target."
    )

breathe_projects = {"TypeSafeRegister": str(Path(doxygen_xml_dir))}
breathe_default_project = "TypeSafeRegister"