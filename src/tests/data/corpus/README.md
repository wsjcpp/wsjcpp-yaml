# The corpus of YAML files

What the library is measured on. Every `*.yml` file of the three directories is read by
`test_corpus` and written back; `oracle.py` compares the result with what PyYAML reads in the
same file. So it is seen at once what the library can not read yet — and whether a change made
it worse.

- `pyyaml/` — what PyYAML writes with the defaults of `yaml.dump`: this is what a program gets
  from python, and the library has to read it. `gen.py` makes the files (`python3 gen.py` here).
  `snapshot_small.yml` is the snapshot of the client of `bo` as it writes it.
- `handmade/` — written by hand: the markers of a document, tabs, CRLF, a duplicate key, escapes,
  empty values, a sequence of mappings, a root sequence. Two files are not valid YAML on purpose:
  `broken.yml` and `tabs.yml`.
- `parts/` — the parts of a `config.yml` of `bo` one by one: what exactly the library stumbles over.

## To run it

`test_corpus` runs together with the other tests (`ctest`), it always passes: a file the library
can not read is a line `FAIL` in the results, not a red test. The results are in
`<build>/src/tests/corpus-results/`: `index.txt` (a line for every file), `.tree` (the tree as
the library made it) and `.out.yml` (what it wrote back).

The comparison needs python3 with PyYAML:

```sh
$ python3 src/tests/data/corpus/oracle.py --results tmp/linux_release/src/tests/corpus-results
parsed      13/25
round-trip  9/25
identical   2/7
refused     1/2
```

- **parsed** — the valid files the library reads;
- **round-trip** — of those, the ones it writes back so that PyYAML reads the same as in the
  original;
- **identical** — the handwritten files that come back byte for byte: the library keeps the
  formatting of a file (comments, empty lines, quotes, indents);
- **refused** — the files that are not YAML: the library must refuse them too.

## The score

`score.txt` keeps these numbers. They may only grow: when a change makes one of them less,
`oracle.py` fails (the exit code is 1) and names the number — in the CI too. When a change makes
them grow, the new ones are written with

```sh
$ python3 src/tests/data/corpus/oracle.py --results <build>/src/tests/corpus-results --update
```

A file is added to the corpus by putting it into one of the directories (cmake looks the list
over again) and running `oracle.py --update` once: the new file counts from then on.
