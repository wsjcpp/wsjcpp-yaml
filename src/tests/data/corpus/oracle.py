#!/usr/bin/env python3
"""The oracle of the corpus: what wsjcpp-yaml reads and writes back against what PyYAML reads
in the same files.

    python3 src/tests/data/corpus/oracle.py --results <build>/src/tests/corpus-results

Two directories of data:

- corpus/ — what does not work yet. Every file is read by test_corpus (the results are its
  index.txt and *.out.yml) and gets its level:
      nothing < parsed < round-trip < identical      (handmade/ only has the last one)
      nothing < refused                               (a file that is not YAML)
  parsed: the library reads it; round-trip: what it wrote back is what PyYAML reads in the
  original; identical: the file comes back byte for byte (the formatting is kept).
  score.txt keeps the level of every file. A level may only go up: a drop fails (the exit code
  is 1), in the CI too. A higher level, or a new file, is written with --update.
- fixed/ — what works. A file at its top level leaves the corpus with --promote: it is moved
  to fixed/ (and what the library wrote back is saved next to it as *.expected.yml when it is
  not the file itself). From then on it is guarded twice: by the test test_fixed of ctest,
  without python, and by this oracle — what PyYAML reads in the file and in the expected
  text must be the same.
"""
import argparse
import os
import shutil
import sys

try:
    import yaml
except ImportError:
    print("python3 with PyYAML is needed (pip install pyyaml); the corpus is not checked")
    sys.exit(2)

DATA_DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))  # src/tests/data
GROUPS = ("pyyaml", "scalars", "handmade", "parts")
LEVELS = ["nothing", "parsed", "round-trip", "identical"]
ORDER = {"nothing": 0, "parsed": 1, "round-trip": 2, "identical": 3, "refused": 4}


def read_text(path):
    with open(path, "rb") as f:
        return f.read().decode("utf-8", errors="replace")


def load_yaml(path_or_text, is_text=False):
    """what PyYAML reads; ('not yaml', why) when it is not valid YAML"""
    try:
        text = path_or_text if is_text else read_text(path_or_text)
        return yaml.safe_load(text)
    except Exception as ex:  # pylint: disable=broad-except
        return ("not yaml", str(ex).replace("\n", " ")[-70:])


def group_files(group, kind):
    """'handmade/blanks.yml' for every file of data/<kind>/<group>/ except *.expected.yml"""
    directory = os.path.join(DATA_DIR, kind, group)
    if not os.path.isdir(directory):
        return []
    return [group + "/" + name for name in sorted(os.listdir(directory))
            if name.endswith(".yml") and not name.endswith(".expected.yml")]


def files_of(kind):
    files = []
    for group in GROUPS:
        files.extend(group_files(group, kind))
    return files


def stem(relative):
    return relative[:-4].replace("/", "__")


def top_level(relative):
    """the level at which a file works and may leave the corpus"""
    return "identical" if relative.startswith("handmade/") else "round-trip"


def read_score(path):
    score = {}
    if not os.path.exists(path):
        return score
    for line in read_text(path).split("\n"):
        parts = line.split()
        if len(parts) == 2 and not line.startswith("#"):
            score[parts[0]] = parts[1]
    return score


def write_score(path, score):
    lines = [
        "# What every file of the corpus manages today (written by oracle.py). A level may only",
        "# go up:",
        "#     nothing < parsed < round-trip < identical   (identical is for handmade/ only)",
        "#     nothing < refused                            (a file that is not YAML)",
        "# A file at its top level (round-trip; identical in handmade/) leaves the corpus:",
        "#     python3 oracle.py --results <build>/src/tests/corpus-results --promote",
        "# The files that are not YAML stay: they must go on being refused",
        "",
    ]
    for relative in sorted(score):
        lines.append("%s %s" % (relative, score[relative]))
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")


def levels_of_corpus(corpus, results, index):
    """the level of every file of the corpus and a line about each"""
    levels = {}
    lines = []
    for relative in files_of("corpus"):
        original = os.path.join(corpus, relative)
        text = read_text(original)
        expected = load_yaml(original)
        status = index.get(relative, ("NOT RUN", "0", "the file is not in the index of test_corpus"))
        level = "nothing"
        note = ""
        if isinstance(expected, tuple):
            if status[0] == "FAIL":
                level = "refused"
                note = "refused, as PyYAML refuses it"
            else:
                note = "PyYAML refuses the file (%s), the library does not (%s)" % (expected[1], status[0])
        elif status[0] != "OK":
            note = "not read: " + status[2][:70]
        else:
            level = "parsed"
            written_path = os.path.join(results, stem(relative) + ".out.yml")
            written = read_text(written_path) if os.path.exists(written_path) else None
            try:
                got = yaml.safe_load(written) if written is not None else None
            except Exception as ex:  # pylint: disable=broad-except
                got = ("error", str(ex).replace("\n", " ")[-60:])
            if got == expected:
                level = "round-trip"
                note = "read, written back = what PyYAML reads"
            elif written is None:
                note = "read, but there is no *.out.yml for it"
            elif isinstance(got, tuple):
                note = "read, but PyYAML can not read what it wrote back (%s)" % got[1]
            else:
                note = "read, but what it wrote back differs from the original"
            if level == "round-trip" and relative.startswith("handmade/") and written == text:
                level = "identical"
                note = "read, written back byte for byte"
        levels[relative] = level
        lines.append("%-11s %-56s %s" % (level, relative, note))
    return levels, lines


def check_fixed(fixed):
    """every file of fixed/: what PyYAML reads in it and in its expected text is the same"""
    problems = []
    for relative in files_of("fixed"):
        original = os.path.join(fixed, relative)
        expected_path = original[:-4] + ".expected.yml"
        if not os.path.exists(expected_path):
            expected_path = original
        a = load_yaml(original)
        b = load_yaml(expected_path)
        if isinstance(a, tuple) or a != b:
            problems.append(relative)
    return problems


def main():
    corpus = os.path.join(DATA_DIR, "corpus")
    fixed = os.path.join(DATA_DIR, "fixed")
    parser = argparse.ArgumentParser(description="the corpus of wsjcpp-yaml against PyYAML")
    parser.add_argument("--results", help="corpus-results in the build directory (test_corpus)")
    parser.add_argument("--score", default=os.path.join(corpus, "score.txt"), help="score.txt")
    parser.add_argument("--update", action="store_true", help="write the levels that grew into score.txt")
    parser.add_argument("--promote", action="store_true",
                        help="move the files at their top level from the corpus to ../fixed")
    args = parser.parse_args()

    index = {}
    if args.results:
        path = os.path.join(args.results, "index.txt")
        if os.path.exists(path):
            for line in read_text(path).split("\n"):
                parts = line.split("\t")
                if len(parts) >= 2:
                    index[parts[0]] = (parts[1], parts[2] if len(parts) > 2 else "", parts[3] if len(parts) > 3 else "")

    ret = 0
    levels, lines = levels_of_corpus(corpus, args.results or "", index)
    print("\n".join(lines))
    counts = {}
    for level in levels.values():
        counts[level] = counts.get(level, 0) + 1
    print("")
    print("the corpus: %d files: %s" % (len(levels), ", ".join(
        "%s %d" % (level, counts[level]) for level in ORDER if level in counts)))

    recorded = read_score(args.score)
    worse = ["%s %s, was %s" % (relative, levels[relative], recorded[relative])
             for relative in sorted(levels)
             if relative in recorded and ORDER[levels[relative]] < ORDER[recorded[relative]]]
    grew = ["%s %s" % (relative, levels[relative]) for relative in sorted(levels)
            if relative not in recorded or ORDER[levels[relative]] > ORDER[recorded[relative]]]
    gone = [relative for relative in recorded if relative not in levels]

    ready = []
    if args.results:
        ready = sorted(relative for relative, level in levels.items() if level == top_level(relative))

    if worse:
        print("\nREGRESSION: " + "; ".join(worse) + " — a level may only go up (see %s)" % args.score)
        ret = 1
    if grew:
        if args.update or args.promote:
            print("\nWritten to %s: %s" % (args.score, "; ".join(grew)))
        else:
            print("\nThe level grew (to write it into %s run with --update): %s" % (args.score, "; ".join(grew)))
    if gone and (args.update or args.promote):
        print("Gone from the corpus: %s" % ", ".join(gone))

    if ready:
        print("\nAt the top level, ready to leave the corpus: %s" % ", ".join(ready))
        if args.promote:
            for relative in ready:
                target = os.path.join(fixed, relative)
                os.makedirs(os.path.dirname(target), exist_ok=True)
                shutil.move(os.path.join(corpus, relative), target)
                written = read_text(os.path.join(args.results, stem(relative) + ".out.yml"))
                if written != read_text(target):
                    with open(target[:-4] + ".expected.yml", "w", encoding="utf-8", newline="") as f:
                        f.write(written)
                with_expected = written != read_text(target)
                print("moved to fixed: %s%s" % (relative, " (with *.expected.yml)" if with_expected else ""))
            levels = {k: v for k, v in levels.items() if k not in ready}

    if args.update or args.promote or not recorded:
        write_score(args.score, levels)

    problems = check_fixed(fixed)
    n_fixed = len(files_of("fixed"))
    if problems:
        print("\nREGRESSION in fixed/: what PyYAML reads differs from the expected text: %s" % ", ".join(problems))
        ret = 1
    elif n_fixed:
        print("fixed: %d files, all as PyYAML reads them" % n_fixed)

    if not args.results:
        print("(without --results the corpus is not measured: only fixed/ is checked)")
    return ret


if __name__ == "__main__":
    sys.exit(main())
