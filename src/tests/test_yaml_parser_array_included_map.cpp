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

  std::string sTestYaml = "#test array included map\n"
                          "param1: none value1 # it's value for something # olala  \n"
                          "array-test2 : #    some comment 2   \n"
                          "  - value21 # comment v21 \n"
                          "  - value22 # comment v22 \n"
                          "  - true # comment true \n"
                          "  # some\n"
                          "array-and-map:\n"
                          "  - submap-param1: v01\n"
                          "    submap-param2: v02\n"
                          "  - submap-param1: v11\n"
                          "    submap-param2: v12\n"
                          "param2: v2\n";

  sea5kg::yaml yaml;
  std::string sError;
  if (!yaml.load_from_string("map_in_array", sTestYaml, sError)) {
    std::cerr << sError << std::endl;
    return -1;
  }

  sea5kg::yaml_node *pItem = nullptr;

  int ret = 0;
  if (yaml.get_root()->get_element("param1")->get_value() != "none value1") {
    std::cerr << "Failed check 'param1-value' " << std::endl;
    ret = -1;
  }

  if (
    yaml.get_root()->get_element("param1")->get_place_in_file().get_line() !=
    "param1: none value1 # it's value for something # olala  "
  ) {
    std::cerr << "Failed check 'param1-line' " << std::endl;
    ret = -1;
  }

  if (yaml.get_root()->get_element("param1")->get_place_in_file().get_line_number() != 1) {
    std::cerr << "Failed check 'param1-original-number-of-line' " << std::endl;
    ret = -1;
  }

  if (yaml.get_root()->get_element("param1")->get_comment() != "it's value for something # olala") {
    std::cerr << "Failed check 'param1-original-number-of-line' " << std::endl;
    ret = -1;
  }

  if (yaml.get_root()->get_element("array-test2")->get_length() != 3) {
    std::cerr << "Failed check 'array-test2-length' " << std::endl;
    ret = -1;
  }

  if (yaml.get_root()->get_element("array-test2")->get_comment() != "some comment 2") {
    std::cerr << "Failed check 'array-test2-comment' " << std::endl;
    ret = -1;
  }

  pItem = yaml.get_root()->get_element("array-test2")->get_element(0);

  if (pItem->get_value() != "value21") {
    std::cerr << "Failed check 'array-test2-element0-value' " << std::endl;
    ret = -1;
  }

  if (pItem->get_comment() != "comment v21") {
    std::cerr << "Failed check 'array-test2-element0-comment' " << std::endl;
    ret = -1;
  }

  pItem = yaml.get_root()->get_element("array-test2")->get_element(1);

  if (yaml.get_root()->get_element("array-test2")->get_element(1)->get_value() != "value22") {
    std::cerr << "Failed check 'array-test2-element1-value' " << std::endl;
    ret = -1;
  }

  if (yaml.get_root()->get_element("array-test2")->get_element(1)->get_comment() != "comment v22") {
    std::cerr << "Failed check 'array-test2-element1-comment' " << std::endl;
    ret = -1;
  }

  pItem = yaml.get_root()->get_element("array-test2")->get_element(2);

  if (pItem->get_value() != "true") {
    std::cerr << "Failed check 'array-test2-element2-value' " << std::endl;
    ret = -1;
  }

  if (pItem->get_comment() != "comment true") {
    std::cerr << "Failed check 'array-test2-element2-comment' " << std::endl;
    ret = -1;
  }

  if (yaml.get_root()->get_element("array-and-map")->get_length() != 2) {
    std::cerr << "Failed check 'array-and-map-length' " << std::endl;
    ret = -1;
  }

  pItem = yaml.get_root()->get_element("array-and-map")->get_element(0);

  if (pItem->get_element("submap-param1")->get_value() != "v01") {
    std::cerr << "Failed check 'array-and-map-element0-value' " << std::endl;
    ret = -1;
  }

  if (pItem->get_element("submap-param2")->get_value() != "v02") {
    std::cerr << "Failed check 'array-and-map-element0-value' " << std::endl;
    ret = -1;
  }

  pItem = yaml.get_root()->get_element("array-and-map")->get_element(1);

  if (pItem->get_element("submap-param1")->get_value() != "v11") {
    std::cerr << "Failed check 'array-and-map-element1-value' " << std::endl;
    ret = -1;
  }

  if (pItem->get_element("submap-param2")->get_value() != "v12") {
    std::cerr << "Failed check 'array-and-map-element1-value' " << std::endl;
    ret = -1;
  }

  if (yaml.get_root()->get_element("param2")->get_value() != "v2") {
    std::cerr << "Failed check 'param2-value' " << std::endl;
    ret = -1;
  }

  std::string sSaved = "";
  if (!yaml.save_to_string(sSaved, sError)) {
    std::cerr << "Failed check 'save_to_string' " << std::endl;
    ret = -1;
  } else {
    std::string sExpected = "# test array included map\n" // expected
                            "param1: none value1 # it's value for something # olala\n"
                            "array-test2: # some comment 2\n"
                            "  - value21 # comment v21\n"
                            "  - value22 # comment v22\n"
                            "  - true # comment true\n"
                            "  # some\n"
                            "array-and-map:\n"
                            "  - submap-param1: v01\n"
                            "    submap-param2: v02\n"
                            "  - submap-param1: v11\n"
                            "    submap-param2: v12\n"
                            "param2: v2\n";
    if (sSaved != sExpected) {
      std::cerr << "Expected '" << sExpected << "', but got '" << sSaved << "'" << std::endl;
      ret = -1;
    }
  }
  return ret;
}