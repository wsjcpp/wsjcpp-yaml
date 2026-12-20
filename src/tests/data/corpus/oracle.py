#!/usr/bin/env python3
"""The oracle of the corpus: what wsjcpp-yaml read and wrote back (the results of test_corpus)
against what PyYAML reads in the same files.

    python3 src/tests/data/corpus/oracle.py --results <build>/src/tests/corpus-results

For every file of the corpus (the *.yml files of the subdirectories of this one):
  - a file PyYAML refuses (it is not valid YAML) must be refused by the library too;
  - a valid file must be read, and what the library wrote back must be what PyYAML reads in
    the original;
  - a file written by hand (handmade/) must come back byte for byte: the library keeps the
    formatting of a file.

The numbers are compared with score.txt: they may only grow. A drop fails (the exit code is 1).
When the numbers grew, run with --update to write them into score.txt.
"""
import argparse
import os
import sys

try:
    import yaml
except ImportError:
    print("python3 with PyYAML is needed (pip install pyyaml); the corpus is not checked")
    sys.exit(2)

GROUPS = ("pyyaml", "handmade", "parts")


def read_text(path):
    with open(path, "rb") as f:
        return f.read().decode("utf-8", errors="replace")


def load_yaml(path):
    """what PyYAML reads in the file; None when the file is not valid YAML"""
    try:
        return yaml.safe_load(read_text(path))
    except Exception as ex:  # pylint: disable=broad-except
        return ("not yaml", str(ex).replace("\n", " ")[-70:])


def corpus_files(corpus):
    files = []
    for group in GROUPS:
        directory = os.path.join(corpus, group)
        for name in sorted(os.listdir(directory)):
            if name.endswith(".yml"):
                files.append(group + "/" + name)
    return files


def read_index(results):
    """the index of test_corpus: 'group/file.yml' -> (OK or FAIL, ms, error)"""
    index = {}
    path = os.path.join(results, "index.txt")
    if not os.path.exists(path):
        return index
    for line in read_text(path).split("\n"):
        parts = line.split("\t")
        if len(parts) >= 2:
            index[parts[0]] = (parts[1], parts[2] if len(parts) > 2 else "", parts[3] if len(parts) > 3 else "")
    return index


def stem(relative):
    return relative[:-4].replace("/", "__")


def read_score(path):
    score = {}
    if not os.path.exists(path):
        return score
    for line in read_text(path).split("\n"):
        parts = line.split()
        if len(parts) == 2 and "/" in parts[1]:
            numerator, denominator = parts[1].split("/")
            score[parts[0]] = (int(numerator), int(denominator))
    return score


def write_score(path, score):
    lines = [
        "# The score of the corpus for oracle.py: what wsjcpp-yaml manages today. The numbers",
        "# may only grow; when they grew, the new ones are written with",
        "#     python3 src/tests/data/corpus/oracle.py --results <build>/src/tests/corpus-results --update",
        "#",
        "# parsed     the valid files the library reads",
        "# round-trip  ... and writes back so that PyYAML reads the same as in the original",
        "# identical   the handwritten files that come back byte for byte (the formatting is kept)",
        "# refused     the files that are not YAML: the library must refuse them too",
        "",
    ]
    for name in ("parsed", "round-trip", "identical", "refused"):
        lines.append("%s %d/%d" % (name, score[name][0], score[name][1]))
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")


def main():
    script_dir = os.path.dirname(os.path.abspath(__file__))
    parser = argparse.ArgumentParser(description="the corpus of wsjcpp-yaml against PyYAML")
    parser.add_argument("--corpus", default=script_dir, help="the directory of the corpus (this one by default)")
    parser.add_argument("--results", required=True, help="corpus-results in the build directory (test_corpus)")
    parser.add_argument("--score", default=None, help="score.txt (in the corpus by default)")
    parser.add_argument("--update", action="store_true", help="write the new numbers into score.txt")
    args = parser.parse_args()
    score_path = args.score if args.score else os.path.join(args.corpus, "score.txt")

    index = read_index(args.results)
    if not index:
        print("ERROR: %s/index.txt is not found or is empty: test_corpus did not run" % args.results)
        return 1

    score = {"parsed": [0, 0], "round-trip": [0, 0], "identical": [0, 0], "refused": [0, 0]}
    lines = []
    for relative in corpus_files(args.corpus):
        original = os.path.join(args.corpus, relative)
        text = read_text(original)
        expected = load_yaml(original)
        status = index.get(relative, ("NOT RUN", "0", "the file is not in the index of test_corpus"))
        note = ""
        if isinstance(expected, tuple):
            score["refused"][1] += 1
            if status[0] == "FAIL":
                score["refused"][0] += 1
                note = "refused, as PyYAML refuses it"
            else:
                note = "PyYAML refuses the file (%s), the library does not (%s)" % (expected[1], status[0])
        else:
            score["parsed"][1] += 1
            score["round-trip"][1] += 1
            if status[0] != "OK":
                note = "not read: " + status[2][:70]
            else:
                score["parsed"][0] += 1
                written = os.path.join(args.results, stem(relative) + ".out.yml")
                try:
                    got = yaml.safe_load(read_text(written))
                except Exception as ex:  # pylint: disable=broad-except
                    got = ("error", str(ex).replace("\n", " ")[-60:])
                if got == expected:
                    score["round-trip"][0] += 1
                    note = "read, written back = what PyYAML reads"
                elif isinstance(got, tuple):
                    note = "read, but PyYAML can not read what it wrote back (%s)" % got[1]
                else:
                    note = "read, but what it wrote back differs from the original"
                if relative.startswith("handmade/"):
                    score["identical"][1] += 1
                    if read_text(written) == text:
                        score["identical"][0] += 1
                    else:
                        note += "; the formatting is not kept"
        lines.append("%-56s %s" % (relative, note))

    print("\n".join(lines))
    print("")
    for name in ("parsed", "round-trip", "identical", "refused"):
        print("%-11s %d/%d" % (name, score[name][0], score[name][1]))

    recorded = read_score(score_path)
    if not recorded:
        print("\nThere is no score yet: it is written to %s" % score_path)
        write_score(score_path, score)
        return 0
    worse = []
    changed = []
    for name, (now, total) in score.items():
        was, was_total = recorded.get(name, (0, 0))
        if now < was:
            worse.append("%s %d/%d, was %d/%d" % (name, now, total, was, was_total))
        elif now > was or total != was_total:
            changed.append("%s %d/%d, was %d/%d" % (name, now, total, was, was_total))
    if worse:
        print("\nREGRESSION: " + "; ".join(worse) + " — the score may only grow (see %s)" % score_path)
        return 1
    if changed:
        if args.update:
            write_score(score_path, score)
            print("\nThe score is updated in %s: %s" % (score_path, "; ".join(changed)))
        else:
            print("\nThe score grew: %s\nTo write it into %s run with --update" % ("; ".join(changed), score_path))
    else:
        print("\nThe score is as recorded in %s" % score_path)
    return 0


if __name__ == "__main__":
    sys.exit(main())
