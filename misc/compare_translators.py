#! /usr/bin/env python3

"""
Compares the C++ translator ('probfd translate') with the Python translator
(translate/translate.py) on a set of PDDL tasks.

Both translators run on every task with the same options, and their output
files (the probabilistic SAS task and the mutexes) are compared byte for byte.
The tasks are the .pddl files below the benchmark directory whose names do not
contain 'domain'. Their domain files are found by the naming rules of the
driver.
"""

import argparse
import concurrent.futures
import filecmp
import os
import subprocess
import sys
import time

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PYTHON_TRANSLATOR = os.path.join(REPO, "translate", "translate.py")
OUTPUT_FILES = ["output.psas", "output.mutexes"]


def parse_args():
    # The options of the translators follow '--', so that they are not
    # mistaken for options of this script.
    argv = sys.argv[1:]
    translator_options = []
    if "--" in argv:
        translator_options = argv[argv.index("--") + 1:]
        argv = argv[:argv.index("--")]

    parser = argparse.ArgumentParser(
        description=__doc__,
        epilog="Options after '--' are passed to both translators.")
    parser.add_argument("benchmarks", help="directory with the PDDL tasks")
    parser.add_argument("probfd", help="path to the probfd executable")
    parser.add_argument("output", help="directory for the output files")
    parser.add_argument("--jobs", type=int, default=os.cpu_count(),
                        help="number of translations run at the same time")
    parser.add_argument("--timeout", type=float, default=300,
                        help="time limit of each translation in seconds")
    parser.add_argument("--filter", default="",
                        help="only tasks whose path contains this text")
    parser.add_argument("--hash-seed", default="0",
                        help="PYTHONHASHSEED of the Python translator")
    args = parser.parse_args(argv)
    args.translator_options = translator_options
    return args


def find_domain(task):
    """The domain file of the task, as in driver/util.py."""
    dirname, basename = os.path.split(task)
    root, ext = os.path.splitext(basename)
    for name in ["domain.pddl", root + "-domain" + ext,
                 basename[:3] + "-domain.pddl", "domain_" + basename,
                 "domain-" + basename]:
        path = os.path.join(dirname, name)
        if os.path.exists(path):
            return path
    return None


def find_tasks(benchmarks, text):
    tasks = []
    for dirpath, _, files in os.walk(benchmarks):
        for name in files:
            path = os.path.join(dirpath, name)
            relative = os.path.relpath(path, benchmarks).replace(os.sep, "/")
            if (name.endswith(".pddl") and "domain" not in name and
                    text in relative):
                tasks.append(path)
    return sorted(tasks)


def run_translator(command, directory, env, timeout):
    """Runs the translator in the directory and returns its status."""
    os.makedirs(directory, exist_ok=True)
    for name in OUTPUT_FILES:
        if os.path.exists(os.path.join(directory, name)):
            os.remove(os.path.join(directory, name))
    start = time.perf_counter()
    try:
        with open(os.path.join(directory, "log.txt"), "w") as log:
            process = subprocess.run(command, cwd=directory, env=env,
                                     stdout=log, stderr=subprocess.STDOUT,
                                     timeout=timeout)
        status = str(process.returncode)
    except subprocess.TimeoutExpired:
        status = "timeout"
    return status, time.perf_counter() - start


def compare(task, args):
    relative = os.path.relpath(task, args.benchmarks).replace(os.sep, "/")
    directory = os.path.join(args.output, relative[:-len(".pddl")])
    domain = find_domain(task)
    if domain is None:
        return relative, "no-domain", "", "", 0.0, 0.0

    inputs = [os.path.abspath(domain), os.path.abspath(task)]
    python_dir = os.path.join(directory, "python")
    cpp_dir = os.path.join(directory, "cpp")
    python_status, python_time = run_translator(
        [sys.executable, PYTHON_TRANSLATOR] + inputs + args.translator_options,
        python_dir, dict(os.environ, PYTHONHASHSEED=args.hash_seed),
        args.timeout)
    cpp_status, cpp_time = run_translator(
        [os.path.abspath(args.probfd), "translate"] + inputs +
        args.translator_options,
        cpp_dir, os.environ, args.timeout)

    if python_status != "0" or cpp_status != "0":
        result = "error"
    elif all(filecmp.cmp(os.path.join(python_dir, name),
                         os.path.join(cpp_dir, name), shallow=False)
             for name in OUTPUT_FILES):
        result = "identical"
    else:
        result = "different"
    return relative, result, python_status, cpp_status, python_time, cpp_time


def main():
    args = parse_args()
    tasks = find_tasks(args.benchmarks, args.filter)
    counts = {}
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        results = pool.map(lambda task: compare(task, args), tasks)
        for relative, result, python_status, cpp_status, python_time, \
                cpp_time in results:
            counts[result] = counts.get(result, 0) + 1
            print(f"{result:10} {relative}  python: {python_status} "
                  f"({python_time:.2f}s)  cpp: {cpp_status} "
                  f"({cpp_time:.2f}s)", flush=True)
    print(", ".join(f"{count} {result}"
                    for result, count in sorted(counts.items())))
    return 0 if set(counts) <= {"identical", "no-domain"} else 1


if __name__ == "__main__":
    sys.exit(main())
