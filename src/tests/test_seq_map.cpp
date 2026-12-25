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

// The sequences: on the indent of their key (PyYAML writes them this way) or deeper; an
// item that is a scalar, a mapping that begins on the line of its '-', a block on the
// following lines, an array inside the array on one line ('- - a'); an empty item

#include <iostream>
#include <string>
#include <wsjcpp_yaml.h>

#include "helpers.h"

static const char *S_DOCUMENT = R"YAML(list:
- make -j8
- echo "hello world"
- C:\Windows\System32
- 'cd build && ./run: debug #x'
items:
  - name: one
    x: 1
  - name: two
    x: 2
    nested:
      - a
      - b
blocks:
-
  a: 1
  b: 2
- c
inline:
- - 1
  - 2
- - 3
under_key:
- a: 1
  sub:
  - 1
empty_item:
- a
-
- b
same_indent:
  - first
)YAML";

int main() {
    wsjcpp::WsjcppYaml yaml;
    loadYaml(yaml, S_DOCUMENT, "the sequences");
    wsjcpp::WsjcppYamlNode *pRoot = yaml.getRoot();

    wsjcpp::WsjcppYamlNode *pList = pRoot->getElement("list");
    check(pList->isArray() && pList->getLength() == 4, "list: an array of 4 items on the indent of its key");
    if (pList->isArray() && pList->getLength() == 4) {
        check(pList->getElement(0)->getValue() == "make -j8", "list[0]");
        check(pList->getElement(1)->getValue() == "echo \"hello world\"", "list[1]: a plain scalar with quotes inside it");
        check(pList->getElement(2)->getValue() == "C:\\Windows\\System32", "list[2]: a scalar with a colon in it, not a mapping");
        check(pList->getElement(3)->getValue() == "cd build && ./run: debug #x", "list[3]: a single quoted scalar");
        check(pList->getElement(3)->getComment().empty(), "list[3]: the '#' inside the quotes is not a comment");
    }

    wsjcpp::WsjcppYamlNode *pItems = pRoot->getElement("items");
    check(pItems->isArray() && pItems->getLength() == 2, "items: an array of 2 items on a deeper indent");
    if (pItems->isArray() && pItems->getLength() == 2) {
        wsjcpp::WsjcppYamlNode *pOne = pItems->getElement(0);
        check(pOne->isMap() && pOne->getKeys().size() == 2 && pOne->getElement("name")->getValue() == "one"
            && pOne->getElement("x")->getValue() == "1", "items[0]: a mapping that begins on the line of the '-'");
        wsjcpp::WsjcppYamlNode *pTwo = pItems->getElement(1);
        check(pTwo->isMap() && pTwo->getKeys().size() == 3 && pTwo->getElement("name")->getValue() == "two",
            "items[1]: a mapping with 3 keys");
        wsjcpp::WsjcppYamlNode *pNested = pTwo->getElement("nested");
        check(pNested->isArray() && pNested->getLength() == 2 && pNested->getElement(0)->getValue() == "a"
            && pNested->getElement(1)->getValue() == "b", "items[1].nested: an array under a key of the item");
    }

    wsjcpp::WsjcppYamlNode *pBlocks = pRoot->getElement("blocks");
    check(pBlocks->isArray() && pBlocks->getLength() == 2 && pBlocks->getElement(0)->isMap()
        && pBlocks->getElement(0)->getElement("a")->getValue() == "1" && pBlocks->getElement(0)->getElement("b")->getValue() == "2"
        && pBlocks->getElement(1)->isValue() && pBlocks->getElement(1)->getValue() == "c",
        "blocks: '-' alone, then a mapping on the following lines; then a scalar");

    wsjcpp::WsjcppYamlNode *pInline = pRoot->getElement("inline");
    check(pInline->isArray() && pInline->getLength() == 2 && pInline->getElement(0)->isArray()
        && pInline->getElement(0)->getLength() == 2 && pInline->getElement(0)->getElement(0)->getValue() == "1"
        && pInline->getElement(0)->getElement(1)->getValue() == "2" && pInline->getElement(1)->isArray()
        && pInline->getElement(1)->getLength() == 1 && pInline->getElement(1)->getElement(0)->getValue() == "3",
        "inline: an array inside the array, on one line ('- - 1')");

    wsjcpp::WsjcppYamlNode *pUnder = pRoot->getElement("under_key");
    check(pUnder->isArray() && pUnder->getLength() == 1 && pUnder->getElement(0)->getElement("a")->getValue() == "1"
        && pUnder->getElement(0)->getElement("sub")->isArray() && pUnder->getElement(0)->getElement("sub")->getElement(0)->getValue() == "1",
        "under_key: an array under a key of an item, on the indent of the key");

    wsjcpp::WsjcppYamlNode *pEmpty = pRoot->getElement("empty_item");
    check(pEmpty->isArray() && pEmpty->getLength() == 3 && pEmpty->getElement(0)->getValue() == "a"
        && pEmpty->getElement(1)->isValue() && pEmpty->getElement(1)->getValue().empty()
        && pEmpty->getElement(2)->getValue() == "b",
        "empty_item: '-' alone is an empty value, and the next '-' is the next item");

    wsjcpp::WsjcppYamlNode *pSame = pRoot->getElement("same_indent");
    check(pSame->isArray() && pSame->getLength() == 1 && pSame->getElement(0)->getValue() == "first",
        "same_indent: an array on a deeper indent than its key");

    // written back and read again, the document is the same; written back once more, the text
    // does not change (the writer puts an array in an array on the lines a little differently)
    std::string sWritten;
    std::string sError;
    bool bSaved = yaml.saveToString(sWritten, sError);
    wsjcpp::WsjcppYaml again;
    bool bLoadedAgain = bSaved && again.loadFromString("seq_map_written.yml", sWritten, sError);
    std::string sWrittenAgain;
    bool bSavedAgain = bLoadedAgain && again.saveToString(sWrittenAgain, sError);
    check(bSavedAgain && sWrittenAgain == sWritten
        && again.getRoot()->getElement("inline")->getElement(0)->getElement(1)->getValue() == "2"
        && again.getRoot()->getElement("empty_item")->getElement(1)->getValue().empty(),
        "written back, read again and written back once more: the text does not change");

    return testResult();
}
