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

// A scalar that goes over several lines of the file — the writer of PyYAML wraps every
// scalar longer than 80 columns this way. The lines of it are folded: one line break is a
// space, an empty line is a line break; in a double quoted scalar a backslash before the
// end of a line glues the lines together

#include <iostream>
#include <string>
#include <sea5kg_yaml.h>

#include "helpers.h"

static const char *S_DOCUMENT = R"YAML(plain: word0 word1 word2 word3
  word4 word5
with_empty: one

  two
with_two_empty: one


  two
in_list:
- one two
  three
- four
in_list_of_maps:
- name: one two
    three
  other: 1
dq: "one
  two"
dq_empty: "one

  two"
dq_escaped: "one\
  two"
dq_trailing: "one   
  two  "
sq: 'one
  two'
nested:
  line one
  line two
)YAML";

int main() {
  sea5kg::yaml yaml;
  loadYaml(yaml, S_DOCUMENT, "the scalars over several lines");
  checkValue(yaml, "plain", "word0 word1 word2 word3 word4 word5");
  checkValue(yaml, "with_empty", "one\ntwo");
  checkValue(yaml, "with_two_empty", "one\n\ntwo");
  checkValue(yaml, "dq", "one two");
  checkValue(yaml, "dq_empty", "one\ntwo");
  checkValue(yaml, "dq_escaped", "onetwo");
  checkValue(yaml, "dq_trailing", "one two  ");
  checkValue(yaml, "sq", "one two");
  checkValue(yaml, "nested", "line one line two");

  sea5kg::yaml_node *pList = yaml.get_root()->get_element("in_list");
  check(
    pList->is_array() && pList->get_length() == 2 && pList->get_element(0)->get_value() == "one two three" &&
      pList->get_element(1)->get_value() == "four",
    "an item of a list over several lines: the next item is not a part of the scalar"
  );
  sea5kg::yaml_node *pMaps = yaml.get_root()->get_element("in_list_of_maps");
  check(
    pMaps->is_array() && pMaps->get_length() == 1 &&
      pMaps->get_element(0)->get_element("name")->get_value() == "one two three" &&
      pMaps->get_element(0)->get_element("other")->get_value() == "1",
    "a value of an item of a list over several lines: the next key of the item is not a part of it"
  );

  // a scalar over several lines is read as one value, and written back as one line
  std::string sWritten;
  std::string sError;
  bool bSaved = yaml.save_to_string(sWritten, sError);
  check(
    bSaved && sWritten.find("plain: word0 word1 word2 word3 word4 word5\n") != std::string::npos &&
      sWritten.find("with_empty: \"one\\ntwo\"\n") != std::string::npos,
    "written back: a scalar over several lines is one line (a line break in it is escaped):\n" + sWritten
  );

  // what PyYAML writes for a long value of each style (the file wrapped.yml of the corpus)
  sea5kg::yaml file;
  std::string sFileError;
  bool bLoaded = file.load_from_file(find_test_data_file("data/fixed/pyyaml/wrapped.yml"), sFileError);
  check(bLoaded, "wrapped.yml: " + sFileError);
  if (bLoaded) {
    check(
      file.get_root()->get_element("plain")->get_value().length() == 199 &&
        file.get_root()->get_element("plain")->get_value().find("word12 word13 word14") != std::string::npos,
      "wrapped.yml: a plain scalar wrapped by PyYAML"
    );
    check(
      file.get_root()->get_element("quoted")->get_value().length() == 198 &&
        file.get_root()->get_element("quoted")->get_value_quotes() == sea5kg::SEA5KG_YAML_QUOTES_SINGLE,
      "wrapped.yml: a single quoted scalar wrapped by PyYAML"
    );
    check(
      file.get_root()->get_element("dq_long")->get_value().length() == 236 &&
        file.get_root()->get_element("dq_long")->get_value_quotes() == sea5kg::SEA5KG_YAML_QUOTES_SINGLE,
      "wrapped.yml: a scalar with quotes in it, written in single quotes and wrapped by PyYAML"
    );
  }

  return testResult();
}
