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
  std::string sFilepath = find_test_data_file("data/remove-element-from-array.yml");

  sea5kg::yaml yaml;
  std::string sError;
  if (!yaml.load_from_file(sFilepath, sError)) {
    std::cerr << "Error parsing: " << sError << std::endl;
    return -1;
  }

  int ret = 0;

  sea5kg::yaml_node *pArr1 = yaml.get_root()->get_element("arr1");
  if (pArr1->get_length() != 4) {
    std::cerr << "Check failed: arr1 len" << std::endl;
    ret = -1;
  }

  if (pArr1->get_element(0)->get_element("name")->get_value() != "i1") {
    std::cerr << "Check failed: arr1 name0" << std::endl;
    ret = -1;
  }

  if (pArr1->get_element(1)->get_element("name")->get_value() != "i2") {
    std::cerr << "Check failed: arr1 name1" << std::endl;
    ret = -1;
  }

  if (pArr1->get_element(2)->get_element("name")->get_value() != "i3") {
    std::cerr << "Check failed: arr1 name2" << std::endl;
    ret = -1;
  }

  if (pArr1->get_element(3)->get_value() != "very different array items type") {
    std::cerr << "Check failed: arr1 name3" << std::endl;
    ret = -1;
  }

  pArr1->remove_element(1);

  if (pArr1->get_length() != 3) {
    std::cerr << "Check failed: arr1 len (2)" << std::endl;
    ret = -1;
  }

  if (pArr1->get_element(0)->get_element("name")->get_value() != "i1") {
    std::cerr << "Check failed: arr1 name0 (2)" << std::endl;
    ret = -1;
  }

  if (pArr1->get_element(1)->get_element("name")->get_value() != "i3") {
    std::cerr << "Check failed: arr1 name1 (2)" << std::endl;
    ret = -1;
  }

  if (pArr1->get_element(2)->get_value() != "very different array items type") {
    std::cerr << "Check failed: arr1 name2 (2)" << std::endl;
    ret = -1;
  }

  return ret;
}
