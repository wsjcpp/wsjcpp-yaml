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
  sea5kg::yaml yaml;
  std::string sError;
  int ret = 0;
  // a plain key is any text up to the colon: a path, dots and slashes in it
  if (
    !yaml.load_from_string("plain name", "./test10: one", sError) || !yaml.get_root()->has_element("./test10") ||
    yaml.get_root()->get_element("./test10")->get_value() != "one"
  ) {
    std::cerr << "Failed check 'plain name with dots and slashes'" << std::endl;
    ret = -1;
  }

  if (!yaml.load_from_string("name use quotes", "\"./test10\": one", sError)) {
    std::cerr << "Failed check 'name use quotes 1'" << std::endl;
    ret = -1;
  }

  if (yaml.load_from_string("name use quotes", "\"./te\"st10\": one", sError)) {
    std::cerr << "Failed check 'name use quotes 2 - wrong'" << std::endl;
    ret = -1;
  }

  if (!yaml.load_from_string("name use quotes", "\"./te\\\"st10\": one", sError)) {
    std::cerr << "Failed check 'name use quotes 3'" << std::endl;
    ret = -1;
  }

  if (!yaml.load_from_string(
        "array",
        "arr1: \n"
        "  - ./te:11\n"
        "  - \"./te\":11\n",
        sError
      )) {
    std::cerr << "Failed check 'array'" << std::endl;
    ret = -1;
  };

  if (!yaml.get_root()->get_element("arr1")->is_array()) {
    std::cerr << "Failed check 'arr1 is array'" << std::endl;
    ret = -1;
  }

  if (yaml.get_root()->get_element("arr1")->get_length() != 2) {
    std::cerr << "Failed check 'arr1 size 2'" << std::endl;
    ret = -1;
  }

  if (!yaml.get_root()->get_element("arr1")->get_element(0)->is_value()) {
    std::cerr << "Failed check 'arr1 el 0 is value'" << std::endl;
    ret = -1;
  }

  if (yaml.get_root()->get_element("arr1")->get_element(0)->get_value() != "./te:11") {
    std::cerr << "Failed check 'arr1 el 0 is value'" << std::endl;
    ret = -1;
  }

  if (!yaml.get_root()->get_element("arr1")->get_element(1)->is_map()) {
    std::cerr << "Failed check 'arr1 el 1 is map'" << std::endl;
    ret = -1;
  }

  if (!yaml.get_root()->get_element("arr1")->get_element(1)->has_element("./te")) {
    std::cerr << "Failed check 'arr1 el 1 is map'" << std::endl;
    ret = -1;
  }

  if (yaml.get_root()->get_element("arr1")->get_element(1)->get_element("./te")->get_value() != "11") {
    std::cerr << "Failed check 'arr1 el 1 is map'" << std::endl;
    ret = -1;
  }

  return ret;
}