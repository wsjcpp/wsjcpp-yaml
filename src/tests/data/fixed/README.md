# The files that work

Every YAML file here is one the library reads and writes back as it must. They come from the
corpus (`../corpus/`): a file that reached its top level there is moved here by

```sh
$ python3 ../corpus/oracle.py --results <build>/src/tests/corpus-results --promote
```

Two things guard them from then on:

- `test_fixed`, a test of ctest (no python needed): every file is read and written back, and
  the text must be the file itself — or `*.expected.yml` next to it, what the library writes
  back when that differs from the file. The written back text is read and written back once
  more: it must not change.
- `oracle.py`: what PyYAML reads in the file and in the expected text must be the same.

So when a change in the library breaks one of these files, the test is red. Do not edit a file
here to make a test pass: when the library has to change what it writes back, the file goes
back to the corpus first (`git mv` into `../corpus/`, then `oracle.py --results … --update`).
