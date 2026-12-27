# Configuration file for the Sphinx documentation builder.
#
# This file only contains a selection of the most common options. For a full
# list see the documentation:
# https://www.sphinx-doc.org/en/master/usage/configuration.html

from pathlib import Path
import re

# -- Path setup --------------------------------------------------------------

# If extensions (or modules to document with autodoc) are in another directory,
# add these directories to sys.path here. If the directory is relative to the
# documentation root, use os.path.abspath to make it absolute, like shown here.
#
# import os
# import sys
# sys.path.insert(0, os.path.abspath('.'))


# -- Project information -----------------------------------------------------

project = 'FeatherDoc'
copyright = '2026, wuxianggujun and upstream contributors'
author = 'wuxianggujun and upstream contributors'


def load_project_version() -> str:
    repo_root = Path(__file__).resolve().parent.parent
    cmake_lists = (repo_root / 'CMakeLists.txt').read_text(encoding='utf-8')
    match = re.search(
        r'project\([\s\S]*?\bVERSION\s+([0-9]+\.[0-9]+\.[0-9]+)',
        cmake_lists,
    )
    if not match:
        raise RuntimeError('Unable to determine FeatherDoc version from CMakeLists.txt')
    return match.group(1)


version = load_project_version()
release = version

# -- General configuration ---------------------------------------------------

# Add any Sphinx extension module names here, as strings. They can be
# extensions coming with Sphinx (named 'sphinx.ext.*') or your custom
# ones.
extensions = [
]

# Add any paths that contain templates here, relative to this directory.
templates_path = ['_templates']

# List of patterns, relative to source directory, that match files and
# directories to ignore when looking for source files.
# This pattern also affects html_static_path and html_extra_path.
exclude_patterns = [
    '_build',
    'Thumbs.db',
    '.DS_Store',
    # Keep release/governance contract notes in the repository for scripts and
    # tests, but do not publish them as standalone documentation pages.
    '*_zh.rst',
    'document_api_mainline_status_zh_*_archive.rst',
    'automation/*.rst',
    'libreoffice_pdf/**',
]


# -- Options for HTML output -------------------------------------------------

# The theme to use for HTML and HTML Help pages.  See the documentation for
# a list of builtin themes.
#
html_theme = "armstrong"
html_theme_path = ["_themes", ]

# Keep language-local documentation trees from inheriting Sphinx's global
# previous/next relation links, which can point readers back into hidden
# compatibility pages.
html_sidebars = {
    '**': [
        'localtoc.html',
        'sourcelink.html',
        'searchbox.html',
    ],
}


# Add any paths that contain custom static files (such as style sheets) here,
# relative to this directory. They are copied after the builtin static files,
# so a file named "default.css" will overwrite the builtin "default.css".
html_static_path = ['_static']
html_css_files = ['featherdoc.css']


master_doc = 'index'
