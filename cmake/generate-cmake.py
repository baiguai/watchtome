#!/usr/bin/env python3
"""Expand the project CMake template using values from config.sh."""

import os
from pathlib import Path

root = Path(__file__).resolve().parent.parent
target = os.environ["APP_NAME"]
sources = [item for item in os.environ.get("CM_SOURCES", "").splitlines() if item]
libraries = [item for item in os.environ.get("CM_LIBS", "").splitlines() if item]
deps_path = Path(os.environ.get("CMAKE_DEPS_FILE", root / "cmake" / "deps.cmake"))

template = (root / "CMakeLists.txt.in").read_text()
template = template.replace("<<TARGET_NAME>>", target)
template = template.replace("<<SOURCES>>", "\n".join(f"    {item}" for item in sources))
if "<<SPEC_CMAKE_DEPS>>" in template:
    deps = deps_path.read_text() if deps_path.is_file() else ""
    template = template.replace("<<SPEC_CMAKE_DEPS>>", deps.rstrip())

link_lines = []
for library in libraries:
    if "::" in library or "/" not in library:
        value = library
    else:
        value = f"${{CMAKE_SOURCE_DIR}}/{library}"
    link_lines.append(f"target_link_libraries({target} PRIVATE {value})")
if link_lines:
    template = template.rstrip() + "\n\n" + "\n".join(link_lines) + "\n"

(root / "CMakeLists.txt").write_text(template)
