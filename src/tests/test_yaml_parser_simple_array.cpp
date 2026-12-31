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

#include "helpers.h"
#include <iostream>
#include <sea5kg_yaml.h>

int main() {

  std::string sFilepath = find_test_data_file("data/parser-simple-array.yml");
  sea5kg::yaml yaml;
  std::string sError;

  if (!yaml.load_from_file(sFilepath, sError)) {
    std::cerr << "Parsing error " << std::endl;
    return -1;
  }

  sea5kg::yaml_node *pItem = nullptr;

  if (yaml.get_root()->get_element("param1")->get_value() != "none value1") {
    std::cerr << "param1-value" << std::endl;
    return -1;
  }
  if (
    yaml.get_root()->get_element("param1")->get_place_in_file().get_line() !=
    "param1: none value1 # it's value for something # olala  "
  ) {
    std::cerr << "param1-line" << std::endl;
    return -1;
  }

  if (yaml.get_root()->get_element("param1")->get_place_in_file().get_line_number() != 1) {
    std::cerr << "param1-original-number-of-line" << std::endl;
    return -1;
  }
  if (yaml.get_root()->get_element("param1")->get_comment() != "it's value for something # olala") {
    std::cerr << "param1-comment" << std::endl;
    return -1;
  }

  if (yaml.get_root()->get_element("array-test2")->get_length() != 7) {
    std::cerr << "array-test2-length" << std::endl;
    return -1;
  }
  if (yaml.get_root()->get_element("array-test2")->get_comment() != "some comment 2") {
    std::cerr << "array-test2-comment" << std::endl;
    return -1;
  }

  pItem = yaml.get_root()->get_element("array-test2")->get_element(0);
  if (pItem->get_value() != "value21") {
    std::cerr << "array-test2-element0-value" << std::endl;
    return -1;
  }
  if (pItem->get_comment() != "comment v21") {
    std::cerr << "array-test2-element0-comment" << std::endl;
    return -1;
  }

  pItem = yaml.get_root()->get_element("array-test2")->get_element(1);
  if (pItem->get_value() != "value22") {
    std::cerr << "array-test2-element1-value" << std::endl;
    return -1;
  }
  if (pItem->get_comment() != "comment v22") {
    std::cerr << "array-test2-element1-comment" << std::endl;
    return -1;
  }

  if (yaml.get_root()->get_element("array-test2")->get_element(2)->get_value() != "true") {
    std::cerr << "array-test2-element2-value" << std::endl;
    return -1;
  }
  if (
    yaml.get_root()->get_element("array-test2")->get_element(2)->get_place_in_file().get_line() != "  - true # comment true "
  ) {
    std::cerr << "array-test2-element2-line" << std::endl;
    return -1;
  }
  if (yaml.get_root()->get_element("array-test2")->get_element(2)->get_place_in_file().get_line_number() != 5) {
    std::cerr << "array-test2-element2-original-number-of-line" << std::endl;
    return -1;
  }
  if (yaml.get_root()->get_element("array-test2")->get_element(2)->get_comment() != "comment true") {
    std::cerr << "array-test2-element2-comment" << std::endl;
    return -1;
  }

  if (yaml.get_root()->get_element("array-test2")->get_element(3)->get_value() != "falsesome") {
    std::cerr << "array-test2-element3-value" << std::endl;
    return -1;
  }
  if (yaml.get_root()->get_element("array-test2")->get_element(3)->get_place_in_file().get_line() != "  - falsesome   ") {
    std::cerr << "array-test2-element3-line" << std::endl;
    return -1;
  }
  if (yaml.get_root()->get_element("array-test2")->get_element(3)->get_place_in_file().get_line_number() != 7) {
    std::cerr << "array-test2-element3-original-number-of-line" << std::endl;
    return -1;
  }
  if (yaml.get_root()->get_element("array-test2")->get_element(3)->get_comment() != "") {
    std::cerr << "array-test2-element3-comment" << std::endl;
    return -1;
  }

  if (yaml.get_root()->get_element("array-test2")->get_element(4)->get_value() != "free@free") {
    std::cerr << "array-test2-element4-value" << std::endl;
    return -1;
  }
  if (yaml.get_root()->get_element("array-test2")->get_element(4)->get_place_in_file().get_line() != "  - free@free   ") {
    std::cerr << "array-test2-element4-line" << std::endl;
    return -1;
  }
  if (yaml.get_root()->get_element("array-test2")->get_element(4)->get_place_in_file().get_line_number() != 8) {
    std::cerr << "array-test2-element4-original-number-of-line" << std::endl;
    return -1;
  }
  if (yaml.get_root()->get_element("array-test2")->get_element(4)->get_comment() != "") {
    std::cerr << "array-test2-element4-comment" << std::endl;
    return -1;
  }

  if (yaml.get_root()->get_element("array-test2")->get_element(5)->get_value() != "") {
    std::cerr << "array-test2-element5-value" << std::endl;
    return -1;
  }
  if (yaml.get_root()->get_element("array-test2")->get_element(5)->get_place_in_file().get_line() != "  - # empty ") {
    std::cerr << "array-test2-element5-line" << std::endl;
    return -1;
  }
  if (yaml.get_root()->get_element("array-test2")->get_element(5)->get_place_in_file().get_line_number() != 9) {
    std::cerr << "array-test2-element5-original-number-of-line" << std::endl;
    return -1;
  }
  if (yaml.get_root()->get_element("array-test2")->get_element(5)->get_comment() != "empty") {
    std::cerr << "array-test2-element5-comment" << std::endl;
    return -1;
  }

  if (yaml.get_root()->get_element("array-test2")->get_element(6)->get_value() != "1") {
    std::cerr << "array-test2-element6-value" << std::endl;
    return -1;
  }
  if (yaml.get_root()->get_element("array-test2")->get_element(6)->get_place_in_file().get_line() != "  - 1") {
    std::cerr << "array-test2-element6-line" << std::endl;
    return -1;
  }
  if (yaml.get_root()->get_element("array-test2")->get_element(6)->get_place_in_file().get_line_number() != 10) {
    std::cerr << "array-test2-element6-original-number-of-line" << std::endl;
    return -1;
  }
  if (yaml.get_root()->get_element("array-test2")->get_element(6)->get_comment() != "") {
    std::cerr << "array-test2-element6-comment" << std::endl;
    return -1;
  }

  if (yaml.get_root()->get_element("param2")->get_value() != "val2") {
    std::cerr << "param2-value" << std::endl;
    return -1;
  }
  if (yaml.get_root()->get_element("param2")->get_place_in_file().get_line() != "param2: val2 #  value 2 ") {
    std::cerr << "param2-line" << std::endl;
    return -1;
  }
  if (yaml.get_root()->get_element("param2")->get_place_in_file().get_line_number() != 11) {
    std::cerr << "param2-original-number-of-line" << std::endl;
    return -1;
  }
  if (yaml.get_root()->get_element("param2")->get_comment() != "value 2") {
    std::cerr << "param2-comment" << std::endl;
    return -1;
  }

  std::string sSaved = "";
  if (!yaml.save_to_string(sSaved, sError)) {
    std::cerr << "save yaml" << std::endl;
    return -1;
  }

  std::string sExpected = ""
                          "# simple array test\n" // expected
                          "param1: none value1 # it's value for something # olala\n"
                          "array-test2: # some comment 2\n"
                          "  - value21 # comment v21\n"
                          "  - value22 # comment v22\n"
                          "  - true # comment true\n"
                          "  # some\n"
                          "  - falsesome\n"
                          "  - free@free\n"
                          "  - # empty\n"
                          "  - 1\n"
                          "param2: val2 # value 2\n";

  if (sSaved != sExpected) {
    std::cerr << "yaml_save unexpected" << std::endl;
    return -1;
  }
  return 0;
}
