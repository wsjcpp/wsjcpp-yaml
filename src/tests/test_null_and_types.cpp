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

// What a value is: nothing (is_null), an integer (is_int64, val_int64); '[]' and '{}' are an
// array and a mapping without elements — written back as they are

#include <iostream>
#include <sea5kg_yaml.h>
#include <string>

#include "helpers.h"

static const char *S_DOCUMENT = R"YAML(nothing:
null_lower: null
null_upper: NULL
tilde: ~
quoted_null: 'null'
quoted_empty: ""
zero: 0
false_text: false
empty_array: []
empty_map: {}
nested:
  list:
  - []
  - {}
  - one
  map: {}
  array: []
)YAML";

int main() {
  sea5kg::yaml yaml;
  loadYaml(yaml, S_DOCUMENT, "the kinds of values");
  if (g_nFailedChecks > 0) {
    return testResult();
  }
  sea5kg::yaml_node *pRoot = yaml.get_root();

  // nothing is there
  check(
    pRoot->get_element("nothing")->is_undefined() && pRoot->get_element("nothing")->is_null(),
    "nothing after the colon is a value that is not there"
  );
  checkValue(yaml, "null_lower", "null");
  check(pRoot->get_element("null_lower")->is_null(), "null is a value that is not there");
  check(pRoot->get_element("null_upper")->is_null(), "NULL is a value that is not there");
  check(pRoot->get_element("tilde")->is_null(), "~ is a value that is not there");
  check(!pRoot->get_element("quoted_null")->is_null(), "'null' in quotes is the text null, a value");
  check(!pRoot->get_element("quoted_empty")->is_null(), "\"\" in quotes is an empty text, a value");
  check(
    !pRoot->get_element("zero")->is_null() && !pRoot->get_element("false_text")->is_null(), "0 and false are values"
  );
  check(
    !pRoot->get_element("empty_array")->is_null() && !pRoot->get_element("empty_map")->is_null(),
    "an empty array and an empty mapping are values"
  );

  // '[]' and '{}' are an array and a mapping without elements
  check(
    pRoot->get_element("empty_array")->is_array() && pRoot->get_element("empty_array")->get_length() == 0,
    "[] is an array without elements"
  );
  check(
    pRoot->get_element("empty_map")->is_map() && pRoot->get_element("empty_map")->get_keys().empty(),
    "{} is a mapping without elements"
  );
  sea5kg::yaml_node *pList = pRoot->get_element("nested")->get_element("list");
  check(
    pList->is_array() && pList->get_length() == 3 && pList->get_element(0)->is_array() &&
      pList->get_element(0)->get_length() == 0 && pList->get_element(1)->is_map() &&
      pList->get_element(1)->get_keys().empty() && pList->get_element(2)->get_value() == "one",
    "[] and {} as items of a list"
  );
  check(
    pRoot->get_element("nested")->get_element("map")->is_map() &&
      pRoot->get_element("nested")->get_element("array")->is_array(),
    "[] and {} one level deeper"
  );

  // written back: an empty array is [], an empty mapping is {}
  std::string sWritten;
  std::string sError;
  bool bSaved = yaml.save_to_string(sWritten, sError);
  check(bSaved && sWritten == S_DOCUMENT, "written back the same:\n" + sWritten);

  // the whole document is an empty array (an empty mapping)
  {
    sea5kg::yaml empty;
    std::string sError2;
    bool bLoaded = empty.load_from_string("empty.yml", "[]\n", sError2);
    std::string sWritten2;
    bool bSaved2 = bLoaded && empty.save_to_string(sWritten2, sError2);
    check(
      bSaved2 && empty.get_root()->is_array() && empty.get_root()->get_length() == 0 && sWritten2 == "[]\n",
      "a document that is an empty array is read and written back as []"
    );
    bLoaded = empty.load_from_string("empty.yml", "{}\n", sError2);
    bSaved2 = bLoaded && empty.save_to_string(sWritten2, sError2);
    check(
      bSaved2 && empty.get_root()->is_map() && empty.get_root()->get_keys().empty() && sWritten2 == "{}\n",
      "a document that is an empty mapping is read and written back as {}"
    );
  }

  // a collection in one line that is not empty is an array (a mapping) with its elements
  {
    sea5kg::yaml flow;
    loadYaml(flow, "ports: [\"6379\"]\nsome: {a: 1, b: 2}\n", "collections in one line");
    check(
      flow.get_root()->get_element("ports") != NULL && flow.get_root()->get_element("ports")->is_array() &&
        flow.get_root()->get_element("ports")->get_length() == 1 &&
        flow.get_root()->get_element("ports")->get_element(0)->get_value() == "6379",
      "a collection in one line is an array"
    );
    check(
      flow.get_root()->get_element("some") != NULL && flow.get_root()->get_element("some")->is_map() &&
        flow.get_root()->get_element("some")->get_element("b") != NULL &&
        flow.get_root()->get_element("some")->get_element("b")->get_value() == "2",
      "a mapping in one line is a mapping"
    );
  }

  // the integers
  sea5kg::yaml numbers;
  loadYaml(
    numbers,
    "a: 123\n"
    "b: -5\n"
    "c: +7\n"
    "d: 007\n"
    "e: 9223372036854775807\n"
    "f: -9223372036854775808\n"
    "too_big: 9223372036854775808\n"
    "too_small: -9223372036854775809\n"
    "text: abc\n"
    "tail: 12a\n"
    "real: 1.5\n"
    "sign: -\n"
    "nothing: \n"
    "quoted: '123'\n"
    "list:\n"
    "  - 42\n",
    "the integers"
  );
  if (g_nFailedChecks > 0) {
    return testResult();
  }
  sea5kg::yaml_node *pNumbers = numbers.get_root();
  long long nValue = 0;
  check(
    pNumbers->get_element("a")->is_int64() && pNumbers->get_element("a")->val_int64(nValue) && nValue == 123,
    "123 is the integer 123"
  );
  check(pNumbers->get_element("b")->val_int64(nValue) && nValue == -5, "-5 is the integer -5");
  check(pNumbers->get_element("c")->val_int64(nValue) && nValue == 7, "+7 is the integer 7");
  check(pNumbers->get_element("d")->val_int64(nValue) && nValue == 7, "007 is the integer 7");
  check(pNumbers->get_element("e")->val_int64(nValue) && nValue == 9223372036854775807LL, "the biggest long long");
  check(
    pNumbers->get_element("f")->val_int64(nValue) && nValue == -9223372036854775807LL - 1,
    "-9223372036854775808 is the smallest long long"
  );
  check(!pNumbers->get_element("too_big")->is_int64(), "9223372036854775808 does not fit in a long long");
  check(!pNumbers->get_element("too_small")->is_int64(), "-9223372036854775809 does not fit in a long long");
  check(
    !pNumbers->get_element("text")->is_int64() && !pNumbers->get_element("tail")->is_int64() &&
      !pNumbers->get_element("real")->is_int64() && !pNumbers->get_element("sign")->is_int64(),
    "abc, 12a, 1.5 and the sign alone are not integers"
  );
  check(
    !pNumbers->get_element("nothing")->is_int64() && !pNumbers->get_element("nothing")->val_int64(nValue) &&
      nValue == 0,
    "a value that is not there is not an integer (and val_int64 gives 0)"
  );
  check(!pNumbers->get_element("quoted")->is_int64(), "'123' in quotes is the text 123, not an integer");
  check(
    !pNumbers->get_element("list")->is_int64() && pNumbers->get_element("list")->get_element(0)->val_int64(nValue) &&
      nValue == 42,
    "a list is not an integer, its item 42 is"
  );

  return testResult();
}
