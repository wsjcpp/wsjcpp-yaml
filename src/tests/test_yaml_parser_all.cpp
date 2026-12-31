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

#include <iostream>
#include <sea5kg_yaml.h>

int main() {
  std::string sTestYaml = "# Some comment 1\n"
                          "test10: one\n"
                          "test20: two # some comment 2\n"
                          "\n" // empty line
                          "array30:\n"
                          "  - one31 # this field for test array30\n"
                          "  - two32\n"
                          "  - three33\n"
                          "\n" // empty line
                          "array40: # some comment 3\n"
                          "  - \"one#1\" # some comment\n"
                          "  # some comment\n"
                          "  - \"two#2\"\n"
                          "array50: # some comment 3\n"
                          "  - p1: test501\n"
                          "    p2: test502\n"
                          "  - p1: test503\n"
                          "    p2: test504\n"
                          "\n" // empty line
                          "map60: # some comment 4\n"
                          "  test70: opa1\n"
                          "  test80: opa2";

  sea5kg::yaml yaml;
  std::string sError;
  if (!yaml.load_from_string("parse_all", sTestYaml, sError)) {
    std::cerr << sError << std::endl;
    return -1;
  }

  std::string sSaved1 = "";
  if (!yaml.save_to_string(sSaved1, sError)) {
    std::cerr << sError << std::endl;
    return -1;
  }

  sea5kg::yaml_node *pItem = nullptr;
  if (yaml.get_root()->get_element("test10")->get_value() != "one") {
    std::cerr << "Failed check element 'test10'" << std::endl;
    return -1;
  }
  if (yaml.get_root()->get_element("test20")->get_value() != "two") {
    std::cerr << "Failed check element 'test20'" << std::endl;
    return -1;
  }

  pItem = yaml.get_root()->get_element("array30");
  if (pItem->get_length() != 3) {
    std::cerr << "Failed check element 'array30_length'" << std::endl;
    return -1;
  }

  pItem = yaml.get_root()->get_element("array30")->get_element(0);
  if (pItem->get_value() != "one31") {
    std::cerr << "Failed check element 'test30_value'" << std::endl;
    return -1;
  }
  if (pItem->get_comment() != "this field for test array30") {
    std::cerr << "Failed check element 'test30_comment'" << std::endl;
    return -1;
  }

  pItem = yaml.get_root()->get_element("array30")->get_element(1);
  if (pItem->get_value() != "two32") {
    std::cerr << "Failed check element 'test40_value'" << std::endl;
    return -1;
  }
  if (pItem->get_comment() != "") {
    std::cerr << "Failed check element 'test40_comment'" << std::endl;
    return -1;
  }

  pItem = yaml.get_root()->get_element("array40");
  if (pItem->get_length() != 2) {
    std::cerr << "Failed check element 'array40_length'" << std::endl;
    return -1;
  }

  pItem = yaml.get_root()->get_element("array50");
  if (pItem->get_length() != 2) {
    std::cerr << "Failed check element 'array50_length'" << std::endl;
    return -1;
  }

  pItem = yaml.get_root()->get_element("map60")->get_element("test70");
  if (pItem->get_value() != "opa1") {
    std::cerr << "Failed check element 'test70_value'" << std::endl;
    return -1;
  }

  pItem = yaml.get_root()->get_element("map60")->get_element("test80");
  if (pItem->get_value() != "opa2") {
    std::cerr << "Failed check element 'test80_comment'" << std::endl;
    return -1;
  }

  std::string sSaved2 = "";
  if (!yaml.save_to_string(sSaved2, sError)) {
    std::cerr << sError << std::endl;
    return -1;
  }
  if (sSaved1 != sSaved2) {
    std::cerr << "Expected '" << sSaved2 << "' but got '" << sSaved1 << "'" << std::endl;
    return -1;
  }
}