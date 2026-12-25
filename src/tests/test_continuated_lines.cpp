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

// A scalar that goes over several lines of the file — the writer of PyYAML wraps every
// scalar longer than 80 columns this way. The lines of it are folded: one line break is a
// space, an empty line is a line break; in a double quoted scalar a backslash before the
// end of a line glues the lines together

#include <iostream>
#include <string>
#include <wsjcpp_yaml.h>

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
    wsjcpp::WsjcppYaml yaml;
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

    wsjcpp::WsjcppYamlNode *pList = yaml.getRoot()->getElement("in_list");
    check(pList->isArray() && pList->getLength() == 2 && pList->getElement(0)->getValue() == "one two three"
        && pList->getElement(1)->getValue() == "four",
        "an item of a list over several lines: the next item is not a part of the scalar");
    wsjcpp::WsjcppYamlNode *pMaps = yaml.getRoot()->getElement("in_list_of_maps");
    check(pMaps->isArray() && pMaps->getLength() == 1
        && pMaps->getElement(0)->getElement("name")->getValue() == "one two three"
        && pMaps->getElement(0)->getElement("other")->getValue() == "1",
        "a value of an item of a list over several lines: the next key of the item is not a part of it");

    // a scalar over several lines is read as one value, and written back as one line
    std::string sWritten;
    std::string sError;
    bool bSaved = yaml.saveToString(sWritten, sError);
    check(bSaved && sWritten.find("plain: word0 word1 word2 word3 word4 word5\n") != std::string::npos
        && sWritten.find("with_empty: \"one\\ntwo\"\n") != std::string::npos,
        "written back: a scalar over several lines is one line (a line break in it is escaped):\n" + sWritten);

    // what PyYAML writes for a long value of each style (the file wrapped.yml of the corpus)
    wsjcpp::WsjcppYaml file;
    std::string sFileError;
    bool bLoaded = file.loadFromFile(find_test_data_file("data/fixed/pyyaml/wrapped.yml"), sFileError);
    check(bLoaded, "wrapped.yml: " + sFileError);
    if (bLoaded) {
        check(file.getRoot()->getElement("plain")->getValue().length() == 199
            && file.getRoot()->getElement("plain")->getValue().find("word12 word13 word14") != std::string::npos,
            "wrapped.yml: a plain scalar wrapped by PyYAML");
        check(file.getRoot()->getElement("quoted")->getValue().length() == 198
            && file.getRoot()->getElement("quoted")->getValueQuotes() == wsjcpp::WSJCPP_YAML_QUOTES_SINGLE,
            "wrapped.yml: a single quoted scalar wrapped by PyYAML");
        check(file.getRoot()->getElement("dq_long")->getValue().length() == 236
            && file.getRoot()->getElement("dq_long")->getValueQuotes() == wsjcpp::WSJCPP_YAML_QUOTES_SINGLE,
            "wrapped.yml: a scalar with quotes in it, written in single quotes and wrapped by PyYAML");
    }

    return testResult();
}
