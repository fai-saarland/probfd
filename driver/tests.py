"""
Test module for Fast Downward driver script. Run with

    py.test driver/tests.py
"""

import os
import subprocess
import sys

from .util import REPO_ROOT_DIR, find_domain_filename


def cleanup():
    subprocess.check_call([sys.executable, "fast-downward.py", "--cleanup"],
                          cwd=REPO_ROOT_DIR)


def teardown_module(module):
    cleanup()


def test_automatic_domain_file_name_computation():
    benchmarks_dir = os.path.join(REPO_ROOT_DIR, "benchmarks")
    for dirpath, dirnames, filenames in os.walk(benchmarks_dir):
        for filename in filenames:
            if "domain" not in filename:
                assert find_domain_filename(os.path.join(dirpath, filename))
