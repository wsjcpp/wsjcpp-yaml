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
                          "param1: \"value1\" # v1\n"
                          "param2: \" #$!!!value2\" # val 2\n"
                          "\" param3 olala\" : val 3 # val 3*** \n"
                          "param4: ' #$!!!value4' # val 4\n"
                          "'param5 aha': ' #$!!!value5' # val 5\n"
                          "url: \"https://github.com/sea5kg/sea5kg-yaml\"\n"
                          "issues: https://github.com/sea5kg/sea5kg-yaml/issues\n"
                          "empty: \"\"\n"
                          "array:\n"
                          "  - \"https://github.com/wsjcpp/wsjcpp-core:v0.0.1\"\n";

  sea5kg::yaml yaml;
  std::string sError;
  if (!yaml.load_from_string("parse_quotes", sTestYaml, sError)) {
    std::cerr << "Error parsing: " << sError << std::endl;
    return -1;
  }

  int ret = 0;

  // TODO: .findLine(0)

  if (yaml.get_root()->get_element("param1")->get_value() != "value1") {
    std::cerr << "Check failed: param1" << std::endl;
    ret = -1;
  }

  if (yaml.get_root()->get_element("param1")->get_comment() != "v1") {
    std::cerr << "Check failed: param1-comment" << std::endl;
    ret = -1;
  }

  if (yaml.get_root()->get_element("param2")->get_value() != " #$!!!value2") {
    std::cerr << "Check failed: param2" << std::endl;
    ret = -1;
  }

  if (yaml.get_root()->get_element("param2")->get_comment() != "val 2") {
    std::cerr << "Check failed: param2-comment" << std::endl;
    ret = -1;
  }

  if (yaml.get_root()->get_element(" param3 olala")->get_value() != "val 3") {
    std::cerr << "Check failed: param3 olala" << std::endl;
    ret = -1;
  }

  if (yaml.get_root()->get_element(" param3 olala")->get_comment() != "val 3***") {
    std::cerr << "Check failed: param3 olala comment" << std::endl;
    ret = -1;
  }

  if (yaml.get_root()->get_element("param4")->get_value() != " #$!!!value4") {
    std::cerr << "Check failed: param4 val" << std::endl;
    ret = -1;
  }

  if (yaml.get_root()->get_element("param4")->get_comment() != "val 4") {
    std::cerr << "Check failed: param4 val" << std::endl;
    ret = -1;
  }

  if (yaml.get_root()->get_element("url")->get_value() != "https://github.com/sea5kg/sea5kg-yaml") {
    std::cerr << "Check failed: param4 url-value" << std::endl;
    ret = -1;
  }

  if (yaml.get_root()->get_element("issues")->get_value() != "https://github.com/sea5kg/sea5kg-yaml/issues") {
    std::cerr << "Check failed: param4 issues-value" << std::endl;
    ret = -1;
  }

  if (yaml.get_root()->get_element("empty")->get_value() != "") {
    std::cerr << "Check failed: param4 empty-value" << std::endl;
    ret = -1;
  }

  if (
    yaml.get_root()->get_element("array")->get_element(0)->get_value() != "https://github.com/wsjcpp/wsjcpp-core:v0.0.1"
  ) {
    std::cerr << "Check failed: array-element0-value" << std::endl;
    ret = -1;
  }

  std::string sSaved = "";
  if (!yaml.save_to_string(sSaved, sError)) {
    std::cerr << "Error save: " << sError << std::endl;
    return -1;
  }
  std::string sExpected = "# Some comment 1\n"
                          "param1: \"value1\" # v1\n"
                          "param2: \" #$!!!value2\" # val 2\n"
                          "\" param3 olala\": val 3 # val 3***\n"
                          "param4: ' #$!!!value4' # val 4\n"
                          "'param5 aha': ' #$!!!value5' # val 5\n"
                          "url: \"https://github.com/sea5kg/sea5kg-yaml\"\n"
                          "issues: https://github.com/sea5kg/sea5kg-yaml/issues\n"
                          "empty: \"\"\n"
                          "array:\n"
                          "  - \"https://github.com/wsjcpp/wsjcpp-core:v0.0.1\"\n";
  if (sSaved != sExpected) {
    std::cerr << "Check failed: not equal" << std::endl;
    ret = -1;
  }

  return ret;
}