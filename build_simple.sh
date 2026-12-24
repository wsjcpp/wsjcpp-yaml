#!/bin/bash

# The directory of the repository: the script works with paths relative to it, wherever it is
# started from. The step of the corpus runs after a cd into the build directory, so it goes by
# absolute paths
REPO_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$REPO_DIR" || exit 1

check_ret() {
    if [ $1 -ne 0 ]; then
        echo ""
        echo "!!! FAIL: $2"
        echo "********************************************************************************"
        echo ""
        exit $1
    else
        echo ""
        echo "*** SUCCESS: $2"
        echo "********************************************************************************"
        echo ""
    fi
}

# if [ ! -d tmp/linux_release ]; then
#   mkdir -p tmp/linux_release
# fi

cmake -H. -B./tmp/linux_release -DCMAKE_BUILD_TYPE=Release
check_ret $? "configure"

cmake --build ./tmp/linux_release --config Release
check_ret $? "build"

cd ./tmp/linux_release && ctest --output-on-failure --build-config Release
check_ret $? "tests"

# The corpus of YAML files against PyYAML (src/tests/data/corpus): what the library reads and
# writes back must be what PyYAML reads in the same files; the score of the corpus
# (src/tests/data/corpus/score.txt) may only grow. Needs python3 with PyYAML — without it the
# step is skipped with a hint
if python3 -c "import yaml" 2>/dev/null; then
    python3 "$REPO_DIR/src/tests/data/corpus/oracle.py" --results "$REPO_DIR/tmp/linux_release/src/tests/corpus-results"
    check_ret $? "the corpus against PyYAML"
else
    echo ""
    echo "SKIPPED: the corpus against PyYAML - python3 with PyYAML is not installed (pip install pyyaml)"
fi
