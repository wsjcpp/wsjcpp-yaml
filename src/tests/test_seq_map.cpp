/*
MIT License

Copyright (c) 2019-2026 sea5kg

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

Official Source Code: https://github.com/sea5kg/sea5kg-yaml
*/

// The sequences: on the indent of their key (PyYAML writes them this way) or deeper; an
// item that is a scalar, a mapping that begins on the line of its '-', a block on the
// following lines, an array inside the array on one line ('- - a'); an empty item

#include <iostream>
#include <string>
#include <sea5kg_yaml.h>

#include "helpers.h"

static const char *S_DOCUMENT = R"YAML(list:
- make -j8
- echo "hello world"
- C:\Windows\System32
- 'cd build && ./run: debug #x'
items:
  - name: one
    x: 1
  - name: two
    x: 2
    nested:
      - a
      - b
blocks:
-
  a: 1
  b: 2
- c
inline:
- - 1
  - 2
- - 3
under_key:
- a: 1
  sub:
  - 1
empty_item:
- a
-
- b
same_indent:
  - first
)YAML";

int main() {
  sea5kg::yaml yaml;
  loadYaml(yaml, S_DOCUMENT, "the sequences");
  sea5kg::yaml_node *pRoot = yaml.get_root();

  sea5kg::yaml_node *pList = pRoot->get_element("list");
  check(pList->is_array() && pList->get_length() == 4, "list: an array of 4 items on the indent of its key");
  if (pList->is_array() && pList->get_length() == 4) {
    check(pList->get_element(0)->get_value() == "make -j8", "list[0]");
    check(pList->get_element(1)->get_value() == "echo \"hello world\"", "list[1]: a plain scalar with quotes inside it");
    check(
      pList->get_element(2)->get_value() == "C:\\Windows\\System32", "list[2]: a scalar with a colon in it, not a mapping"
    );
    check(pList->get_element(3)->get_value() == "cd build && ./run: debug #x", "list[3]: a single quoted scalar");
    check(pList->get_element(3)->get_comment().empty(), "list[3]: the '#' inside the quotes is not a comment");
  }

  sea5kg::yaml_node *pItems = pRoot->get_element("items");
  check(pItems->is_array() && pItems->get_length() == 2, "items: an array of 2 items on a deeper indent");
  if (pItems->is_array() && pItems->get_length() == 2) {
    sea5kg::yaml_node *pOne = pItems->get_element(0);
    check(
      pOne->is_map() && pOne->get_keys().size() == 2 && pOne->get_element("name")->get_value() == "one" &&
        pOne->get_element("x")->get_value() == "1",
      "items[0]: a mapping that begins on the line of the '-'"
    );
    sea5kg::yaml_node *pTwo = pItems->get_element(1);
    check(
      pTwo->is_map() && pTwo->get_keys().size() == 3 && pTwo->get_element("name")->get_value() == "two",
      "items[1]: a mapping with 3 keys"
    );
    sea5kg::yaml_node *pNested = pTwo->get_element("nested");
    check(
      pNested->is_array() && pNested->get_length() == 2 && pNested->get_element(0)->get_value() == "a" &&
        pNested->get_element(1)->get_value() == "b",
      "items[1].nested: an array under a key of the item"
    );
  }

  sea5kg::yaml_node *pBlocks = pRoot->get_element("blocks");
  check(
    pBlocks->is_array() && pBlocks->get_length() == 2 && pBlocks->get_element(0)->is_map() &&
      pBlocks->get_element(0)->get_element("a")->get_value() == "1" &&
      pBlocks->get_element(0)->get_element("b")->get_value() == "2" && pBlocks->get_element(1)->is_value() &&
      pBlocks->get_element(1)->get_value() == "c",
    "blocks: '-' alone, then a mapping on the following lines; then a scalar"
  );

  sea5kg::yaml_node *pInline = pRoot->get_element("inline");
  check(
    pInline->is_array() && pInline->get_length() == 2 && pInline->get_element(0)->is_array() &&
      pInline->get_element(0)->get_length() == 2 && pInline->get_element(0)->get_element(0)->get_value() == "1" &&
      pInline->get_element(0)->get_element(1)->get_value() == "2" && pInline->get_element(1)->is_array() &&
      pInline->get_element(1)->get_length() == 1 && pInline->get_element(1)->get_element(0)->get_value() == "3",
    "inline: an array inside the array, on one line ('- - 1')"
  );

  sea5kg::yaml_node *pUnder = pRoot->get_element("under_key");
  check(
    pUnder->is_array() && pUnder->get_length() == 1 && pUnder->get_element(0)->get_element("a")->get_value() == "1" &&
      pUnder->get_element(0)->get_element("sub")->is_array() &&
      pUnder->get_element(0)->get_element("sub")->get_element(0)->get_value() == "1",
    "under_key: an array under a key of an item, on the indent of the key"
  );

  sea5kg::yaml_node *pEmpty = pRoot->get_element("empty_item");
  check(
    pEmpty->is_array() && pEmpty->get_length() == 3 && pEmpty->get_element(0)->get_value() == "a" &&
      pEmpty->get_element(1)->is_value() && pEmpty->get_element(1)->get_value().empty() &&
      pEmpty->get_element(2)->get_value() == "b",
    "empty_item: '-' alone is an empty value, and the next '-' is the next item"
  );

  sea5kg::yaml_node *pSame = pRoot->get_element("same_indent");
  check(
    pSame->is_array() && pSame->get_length() == 1 && pSame->get_element(0)->get_value() == "first",
    "same_indent: an array on a deeper indent than its key"
  );

  // Find the first mapping with a given key and value, even in a mixed array (issue #42).
  {
    sea5kg::yaml files;
    loadYaml(files, "- filepath: a.cpp\n- filepath: b.cpp\n", "root array");
    check(files.find_array_element_where_has("filepath", "b.cpp").node() == files[1].node(), "a root array");
  }
  {
    sea5kg::yaml files;
    loadYaml(files, R"YAML(files:
  - plain
  - other: src/main.cpp
  - filepath:
      name: src/main.cpp
  # two entries with the same path
  - filepath: 'src/main.cpp'
    version: 1
  - filepath: src/main.cpp
    version: 2
  - filepath: ''
  - filepath: null
empty: []
)YAML", "files");
    const sea5kg::yaml_cursor items = files["files"];
    sea5kg::yaml_cursor found = items.find_array_element_where_has("filepath", "src/main.cpp");
    check(found["version"].val_int() == 1, "the first matching mapping, with quotes removed");
    found["version"] = 3;
    check(items[3]["version"].val_int() == 3, "the cursor refers to the mapping in the document");
    check(items.find_array_element_where_has("filepath", "").node() == items[5].node(), "an empty string matches");
    check(items.find_array_element_where_has("filepath", "null").is_null(), "a null value has no text to match");
    check(items.find_array_element_where_has("filepath", "main.cpp").is_null(), "no partial matches");
    check(files["empty"].find_array_element_where_has("filepath", "").is_null(), "an empty array");
    check(files["missing"].find_array_element_where_has("filepath", "").is_null(), "a missing array");
    check(files.get_root()->find_array_element_where_has("filepath", "") == NULL, "a mapping is not an array");
    check(!files.get_root()->has_element("missing") && items.size() == 7, "a lookup adds no elements");
  }

  // written back and read again, the document is the same; written back once more, the text
  // does not change (the writer puts an array in an array on the lines a little differently)
  std::string sWritten;
  std::string sError;
  bool bSaved = yaml.save_to_string(sWritten, sError);
  sea5kg::yaml again;
  bool bLoadedAgain = bSaved && again.load_from_string("seq_map_written.yml", sWritten, sError);
  std::string sWrittenAgain;
  bool bSavedAgain = bLoadedAgain && again.save_to_string(sWrittenAgain, sError);
  check(
    bSavedAgain && sWrittenAgain == sWritten &&
      again.get_root()->get_element("inline")->get_element(0)->get_element(1)->get_value() == "2" &&
      again.get_root()->get_element("empty_item")->get_element(1)->get_value().empty(),
    "written back, read again and written back once more: the text does not change"
  );

  return testResult();
}
