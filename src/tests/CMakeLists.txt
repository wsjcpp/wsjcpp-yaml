# MIT License
#
# Copyright (c) 2019-2026 sea5kg
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in all
# copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.
#
# Official Source Code: https://github.com/sea5kg/sea5kg-yaml

file(GLOB ALL_TESTS
     "test_*.cpp"
)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY tests)

list (APPEND TEST_YAML_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/../sea5kg_yaml.cpp")

foreach(_TEST ${ALL_TESTS})
    get_filename_component(TEST_NAME ${_TEST} NAME_WE)
    add_executable(${TEST_NAME}
        ${_TEST}
        ${TEST_YAML_SOURCES}
    )
    target_link_libraries(${TEST_NAME} -lpthread ${SEA5KG_YAML_LIBRARIES})

    add_test(
      NAME ${TEST_NAME}
      COMMAND $<TARGET_FILE:${TEST_NAME}>
    )
    message(${CMAKE_CURRENT_BINARY_DIR}/tests)
    set_target_properties (${TEST_NAME} PROPERTIES RUNTIME_OUTPUT_DIRECTORY tests)
endforeach()

# A header of the build directory with the list of the files of a directory of data: an array
# of the paths relative to src/tests/data/<dir>, for the tests that walk a whole directory.
# *.expected.yml are not listed (they are what the library must write back for a file of fixed),
# and CONFIGURE_DEPENDS makes cmake look again when a file is added or moved
function(wsjcpp_yaml_list_files dir what array header)
    file(GLOB_RECURSE _files CONFIGURE_DEPENDS
        RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}/data/${dir}"
        "${CMAKE_CURRENT_SOURCE_DIR}/data/${dir}/*/*.yml"
    )
    list(FILTER _files EXCLUDE REGEX "\\.expected\\.yml$")
    list(SORT _files)
    set(FILES "")
    foreach(_file ${_files})
        set(FILES "${FILES}    \"${_file}\",\n")
    endforeach()
    set(DIR "${dir}")
    set(WHAT "${what}")
    set(ARRAY "${array}")
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/test_files_list.h.in" "${CMAKE_CURRENT_BINARY_DIR}/${header}" @ONLY)
endfunction()

# The corpus of YAML files (data/corpus): what does not work yet. test_corpus reads every file
# of it and writes the results into a directory of the build, where oracle.py compares them
# with what PyYAML reads in the originals (see data/corpus/README.md)
wsjcpp_yaml_list_files(corpus "the files of the corpus" CORPUS_FILES test_corpus_files.h)
set(SEA5KG_YAML_CORPUS_RESULTS_DIR "${CMAKE_CURRENT_BINARY_DIR}/corpus-results")
file(MAKE_DIRECTORY "${SEA5KG_YAML_CORPUS_RESULTS_DIR}")
target_include_directories(test_corpus PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_compile_definitions(test_corpus PRIVATE
    SEA5KG_YAML_CORPUS_RESULTS_DIR="${SEA5KG_YAML_CORPUS_RESULTS_DIR}"
)

# The files that work (data/fixed): test_fixed reads every one and compares what the library
# writes back with the expected text
wsjcpp_yaml_list_files(fixed "the files that work" FIXED_FILES test_fixed_files.h)
target_include_directories(test_fixed PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")

# A document read from a file, changed by code, written, read and written again: the same text,
# over the files of fixed and of the corpus that the library reads
target_include_directories(test_write_read_write PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
