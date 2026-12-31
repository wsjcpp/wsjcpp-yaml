# The corpus of YAML files

What the library is measured on. A file here is one the library does **not** handle right yet;
as soon as it does, the file leaves for `../fixed/` and becomes a test of ctest.

- `pyyaml/` — what PyYAML writes with the defaults of `yaml.dump`: this is what a program gets
  from python, and the library has to read it. `gen.py` rewrites the files (`python3 gen.py`
  here; the ones that already work and lie in `../fixed/pyyaml/` are not made again).
  `flow_style_wrapped.yml` is a collection in one line that `yaml.dump` wrapped over two lines
  (it does so past 80 columns): a collection in one line has to end on its line, so the file is
  not read yet. The same written with `width=1000` works and lies in `../fixed/pyyaml/`.
- `scalars/` — escapes and quotes, written by hand too, but what matters here is what is read
  and written back, not the bytes of the file.
- `handmade/` — written by hand. Two files are not valid YAML on purpose, `broken.yml` and
  `tabs.yml`: they stay here, the library must go on refusing them. `block_scalar.yml` waits
  for block scalars (`|` and `>`); the rest of what was here works and lies in `../fixed/`
  (`doc.yml` left when the markers `---` and `...` and the spaces before a `#` began to be
  written back as they were).
- `parts/` — the parts of a `config.yml` of `bo` one by one.

## To run it

`test_corpus` runs together with the other tests (`ctest`) and always passes: it reads every
file, writes it back and puts the results into `<build>/src/tests/corpus-results/`
(`index.txt` with a line for every file, `.tree` with the tree as the library made it, `.out.yml`
with what it wrote back).

The comparison needs python3 with PyYAML:

```sh
$ python3 src/tests/data/corpus/oracle.py --results tmp/linux_release/src/tests/corpus-results
```

Every file gets its **level**:

| level | what it means |
| --- | --- |
| `nothing` | the library does not read it |
| `parsed` | the library reads it |
| `round-trip` | … and writes it back so that PyYAML reads the same as in the original |
| `identical` | (handmade only) the file comes back byte for byte — the formatting is kept |
| `refused` | (a file that is not YAML) the library refuses it, as PyYAML does |

The top level is `identical` for `handmade/` and `round-trip` for the rest.

## The score

`score.txt` keeps the level of every file. A level may only go up: when a change makes one of
them go down, `oracle.py` fails (the exit code is 1) and names the file — in the CI too. When a
level grew, or a file was added, it is written with `--update`:

```sh
$ python3 src/tests/data/corpus/oracle.py --results <build>/src/tests/corpus-results --update
```

## From the corpus to the tests

A file at its top level works. It is moved to `../fixed/` with

```sh
$ python3 src/tests/data/corpus/oracle.py --results <build>/src/tests/corpus-results --promote
```

and from then on it is guarded by the test `test_fixed` of ctest (what the library writes back
must be the expected text, without any python) and by `oracle.py` (what PyYAML reads in the file
and in the expected text must be the same) — see `../fixed/README.md`.

So the corpus is the list of what is left to do, and the tests of ctest are what is done: a file
is added here when a defect is found (and gets its line in `score.txt` with `--update`), and it
leaves when the defect is fixed.

A file is added by putting it into one of the directories (cmake looks the list over again).
