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

Official Source Code: https://github.com/wsjcpp/wsjcpp-yaml
*/

// What a value is: nothing (is_null), an integer (is_int64, val_int64); '[]' and '{}' are an
// array and a mapping without elements — written back as they are

#include <iostream>
#include <string>
#include <wsjcpp_yaml.h>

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
  wsjcpp::WsjcppYaml yaml;
  loadYaml(yaml, S_DOCUMENT, "the kinds of values");
  if (g_nFailedChecks > 0) {
    return testResult();
  }
  wsjcpp::WsjcppYamlNode *pRoot = yaml.getRoot();

  // nothing is there
  check(
    pRoot->getElement("nothing")->isUndefined() && pRoot->getElement("nothing")->is_null(),
    "nothing after the colon is a value that is not there"
  );
  checkValue(yaml, "null_lower", "null");
  check(pRoot->getElement("null_lower")->is_null(), "null is a value that is not there");
  check(pRoot->getElement("null_upper")->is_null(), "NULL is a value that is not there");
  check(pRoot->getElement("tilde")->is_null(), "~ is a value that is not there");
  check(!pRoot->getElement("quoted_null")->is_null(), "'null' in quotes is the text null, a value");
  check(!pRoot->getElement("quoted_empty")->is_null(), "\"\" in quotes is an empty text, a value");
  check(!pRoot->getElement("zero")->is_null() && !pRoot->getElement("false_text")->is_null(), "0 and false are values");
  check(
    !pRoot->getElement("empty_array")->is_null() && !pRoot->getElement("empty_map")->is_null(),
    "an empty array and an empty mapping are values"
  );

  // '[]' and '{}' are an array and a mapping without elements
  check(
    pRoot->getElement("empty_array")->isArray() && pRoot->getElement("empty_array")->getLength() == 0,
    "[] is an array without elements"
  );
  check(
    pRoot->getElement("empty_map")->isMap() && pRoot->getElement("empty_map")->getKeys().empty(),
    "{} is a mapping without elements"
  );
  wsjcpp::WsjcppYamlNode *pList = pRoot->getElement("nested")->getElement("list");
  check(
    pList->isArray() && pList->getLength() == 3 && pList->getElement(0)->isArray() &&
      pList->getElement(0)->getLength() == 0 && pList->getElement(1)->isMap() &&
      pList->getElement(1)->getKeys().empty() && pList->getElement(2)->getValue() == "one",
    "[] and {} as items of a list"
  );
  check(
    pRoot->getElement("nested")->getElement("map")->isMap() &&
      pRoot->getElement("nested")->getElement("array")->isArray(),
    "[] and {} one level deeper"
  );

  // written back: an empty array is [], an empty mapping is {}
  std::string sWritten;
  std::string sError;
  bool bSaved = yaml.saveToString(sWritten, sError);
  check(bSaved && sWritten == S_DOCUMENT, "written back the same:\n" + sWritten);

  // the whole document is an empty array (an empty mapping)
  {
    wsjcpp::WsjcppYaml empty;
    std::string sError2;
    bool bLoaded = empty.loadFromString("empty.yml", "[]\n", sError2);
    std::string sWritten2;
    bool bSaved2 = bLoaded && empty.saveToString(sWritten2, sError2);
    check(
      bSaved2 && empty.getRoot()->isArray() && empty.getRoot()->getLength() == 0 && sWritten2 == "[]\n",
      "a document that is an empty array is read and written back as []"
    );
    bLoaded = empty.loadFromString("empty.yml", "{}\n", sError2);
    bSaved2 = bLoaded && empty.saveToString(sWritten2, sError2);
    check(
      bSaved2 && empty.getRoot()->isMap() && empty.getRoot()->getKeys().empty() && sWritten2 == "{}\n",
      "a document that is an empty mapping is read and written back as {}"
    );
  }

  // a collection in one line that is not empty is kept as the text of the value
  {
    wsjcpp::WsjcppYaml flow;
    loadYaml(flow, "ports: [\"6379\"]\nsome: {a: 1, b: 2}\n", "collections in one line");
    checkValue(flow, "ports", "[\"6379\"]");
    checkValue(flow, "some", "{a: 1, b: 2}");
  }

  // the integers
  wsjcpp::WsjcppYaml numbers;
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
  wsjcpp::WsjcppYamlNode *pNumbers = numbers.getRoot();
  long long nValue = 0;
  check(
    pNumbers->getElement("a")->is_int64() && pNumbers->getElement("a")->val_int64(nValue) && nValue == 123,
    "123 is the integer 123"
  );
  check(pNumbers->getElement("b")->val_int64(nValue) && nValue == -5, "-5 is the integer -5");
  check(pNumbers->getElement("c")->val_int64(nValue) && nValue == 7, "+7 is the integer 7");
  check(pNumbers->getElement("d")->val_int64(nValue) && nValue == 7, "007 is the integer 7");
  check(pNumbers->getElement("e")->val_int64(nValue) && nValue == 9223372036854775807LL, "the biggest long long");
  check(
    pNumbers->getElement("f")->val_int64(nValue) && nValue == -9223372036854775807LL - 1,
    "-9223372036854775808 is the smallest long long"
  );
  check(!pNumbers->getElement("too_big")->is_int64(), "9223372036854775808 does not fit in a long long");
  check(!pNumbers->getElement("too_small")->is_int64(), "-9223372036854775809 does not fit in a long long");
  check(
    !pNumbers->getElement("text")->is_int64() && !pNumbers->getElement("tail")->is_int64() &&
      !pNumbers->getElement("real")->is_int64() && !pNumbers->getElement("sign")->is_int64(),
    "abc, 12a, 1.5 and the sign alone are not integers"
  );
  check(
    !pNumbers->getElement("nothing")->is_int64() && !pNumbers->getElement("nothing")->val_int64(nValue) && nValue == 0,
    "a value that is not there is not an integer (and val_int64 gives 0)"
  );
  check(!pNumbers->getElement("quoted")->is_int64(), "'123' in quotes is the text 123, not an integer");
  check(
    !pNumbers->getElement("list")->is_int64() && pNumbers->getElement("list")->getElement(0)->val_int64(nValue) &&
      nValue == 42,
    "a list is not an integer, its item 42 is"
  );

  return testResult();
}
