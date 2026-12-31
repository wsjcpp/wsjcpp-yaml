/*
MIT License

Copyright (c) 2019-2026 wsjcpp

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

// The way from the root of the document to the node the cursor is on: get_current_node_path()
// of the cursor — the names through a slash, an item of an array as [index]

#include <iostream>
#include <sea5kg_yaml.h>
#include <string>

#include "helpers.h"

int main() {
  sea5kg::yaml yaml;
  std::string sDocument = ""
                          "a: 1\n"
                          "m:\n"
                          "  b: 2\n"
                          "  list:\n"
                          "    - x\n"
                          "    - name: y\n"
                          "  matrix:\n"
                          "    - - 1\n"
                          "      - 2\n"
                          "    - - 3\n"
                          "arr:\n"
                          "  - 10\n"
                          "  - 11\n"
                          "\n"
                          "  - 12\n";
  if (!loadYaml(yaml, sDocument, "the document")) {
    return testResult();
  }
  check(yaml.get_cursor().get_current_node_path() == "", "the root: nothing");
  check(yaml["a"].get_current_node_path() == "a", "an element of the root");
  check(yaml["m"].get_current_node_path() == "m", "a mapping of the root");
  check(yaml["m"]["b"].get_current_node_path() == "m/b", "an element of a mapping");
  check(yaml["m"]["list"].get_current_node_path() == "m/list", "an array of a mapping");
  check(yaml["m"]["list"][0].get_current_node_path() == "m/list[0]", "an item of an array");
  check(
    yaml["m"]["list"][1]["name"].get_current_node_path() == "m/list[1]/name", "an element of a mapping that is an item"
  );
  check(yaml["m"]["matrix"][0][1].get_current_node_path() == "m/matrix[0][1]", "an item of an array in an array");
  check(yaml["m"]["matrix"][1][0].get_current_node_path() == "m/matrix[1][0]", "the second item of the outer array");
  check(
    yaml["arr"][2].get_current_node_path() == "arr[2]", "the index counts the items, not the empty lines of the file"
  );
  check(yaml["nope"].get_current_node_path() == "", "an element that is not there: nothing");
  check(yaml["m"]["nope"].get_current_node_path() == "", "an element that is not there, deeper: nothing");
  check(yaml["a"][0].get_current_node_path() == "", "an item under a value: nothing");

  // an element made by code
  yaml["m"]["x"].val(1);
  check(yaml["m"]["x"].get_current_node_path() == "m/x", "an element made by code");
  yaml["m"]["list"].node()->append_element_value("last");
  check(yaml["m"]["list"][2].get_current_node_path() == "m/list[2]", "an item made by code");

  // a name is written as it is, even with a slash in it
  sea5kg::yaml other;
  if (loadYaml(other, "\"a/b\": 1\n", "a name with a slash")) {
    check(other["a/b"].get_current_node_path() == "a/b", "a name with a slash in it");
  }
  return testResult();
}
