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

// A document is made and changed by code: setElement adds an element to a mapping, or replaces
// the one the mapping has under the name, and gives the element its name; find_element looks
// an element up without throwing; get_elements are the children without the empty lines;
// clone is a deep copy; append_element_map and append_element_array add an item to an array;
// clear() leaves an empty document

#include <iostream>
#include <string>
#include <wsjcpp_yaml.h>

#include "helpers.h"

using wsjcpp::WSJCPP_YAML_NODE_VALUE;
using wsjcpp::WSJCPP_YAML_QUOTES_DOUBLE;
using wsjcpp::WSJCPP_YAML_QUOTES_SINGLE;

// a value node with a name, not attached to anything yet
static wsjcpp::WsjcppYamlNode *makeValue(const std::string &sName, const std::string &sValue) {
  wsjcpp::yaml_place_in_file pl;
  wsjcpp::WsjcppYamlNode *pNode = new wsjcpp::WsjcppYamlNode(NULL, NULL, pl, WSJCPP_YAML_NODE_VALUE);
  pNode->setName(sName);
  pNode->setValue(sValue);
  return pNode;
}

int main() {
  // setElement adds, and replaces; the element gets its name and its parent
  {
    wsjcpp::WsjcppYaml yaml;
    wsjcpp::WsjcppYamlNode *pRoot = yaml.getRoot();
    wsjcpp::WsjcppYamlNode *pFirst = makeValue("", "one"); // made without a name
    bool bSet = pRoot->setElement("a", pFirst);
    check(
      bSet && pFirst->getName() == "a" && pFirst->getParent() == pRoot,
      "setElement gives the element its name and makes the map its parent"
    );
    pRoot->setElement("b", makeValue("b", "two"));
    pRoot->setElement("c", makeValue("c", "three"));
    wsjcpp::WsjcppYamlNode *pSecond = makeValue("a", "ONE");
    bSet = pRoot->setElement("a", pSecond);
    check(
      bSet && pRoot->getElement("a") == pSecond && pRoot->getKeys().size() == 3,
      "setElement replaces the element the map has under the name"
    );
    std::vector<std::string> vKeys = pRoot->getKeys();
    check(
      vKeys.size() == 3 && vKeys[0] == "a" && vKeys[1] == "b" && vKeys[2] == "c",
      "the replaced element stays on its place"
    );
    std::string sWritten;
    std::string sError;
    bool bSaved = yaml.saveToString(sWritten, sError);
    check(bSaved && sWritten == "a: ONE\nb: two\nc: three\n", "written back:\n" + sWritten);
  }
  // the quotes of the name are kept when the element was made with its name in quotes
  {
    wsjcpp::WsjcppYaml yaml;
    wsjcpp::yaml_place_in_file pl;
    wsjcpp::WsjcppYamlNode *pNode = new wsjcpp::WsjcppYamlNode(NULL, NULL, pl, WSJCPP_YAML_NODE_VALUE);
    pNode->setName("it's", WSJCPP_YAML_QUOTES_SINGLE);
    pNode->setValue("x");
    yaml.getRoot()->setElement("it's", pNode);
    check(pNode->getNameQuotes() == WSJCPP_YAML_QUOTES_SINGLE, "setElement keeps the quotes the element was made with");
  }
  // the index of the map: after a removal, after a rename
  {
    wsjcpp::WsjcppYaml yaml;
    loadYaml(yaml, "a: 1\nb: 2\nc: 3\nd: 4\n", "four elements");
    if (g_nFailedChecks > 0) {
      return testResult();
    }
    wsjcpp::WsjcppYamlNode *pRoot = yaml.getRoot();
    check(
      pRoot->removeElement("b") && !pRoot->removeElement("no-such") && pRoot->getKeys().size() == 3,
      "removeElement removes, and says there is no such element"
    );
    check(
      pRoot->getElement("c")->getValue() == "3" && pRoot->getElement("d")->getValue() == "4" && !pRoot->hasElement("b"),
      "the elements after the removed one are found under their names"
    );
    pRoot->getElement("c")->setName("renamed");
    check(
      !pRoot->hasElement("c") && pRoot->getElement("renamed")->getValue() == "3",
      "a renamed element is found under its new name only"
    );
    pRoot->getElement("d")->setName("d", WSJCPP_YAML_QUOTES_DOUBLE);
    check(pRoot->hasElement("d"), "the same name in other quotes: the element is found");
  }
  // find_element does not throw
  {
    wsjcpp::WsjcppYaml yaml;
    loadYaml(yaml, "a: 1\nlist:\n  - one\n", "find_element");
    wsjcpp::WsjcppYamlNode *pRoot = yaml.getRoot();
    check(pRoot->find_element("a") == pRoot->getElement("a"), "find_element: the element");
    check(pRoot->find_element("no-such") == NULL, "find_element: NULL when there is no such element");
    check(
      pRoot->getElement("list")->find_element("one") == NULL && pRoot->getElement("a")->find_element("a") == NULL,
      "find_element: NULL for an array and for a value (getElement throws there)"
    );
    bool bThrew = false;
    try {
      pRoot->getElement("list")->getElement("one");
    } catch (const std::runtime_error &) {
      bThrew = true;
    }
    check(bThrew, "getElement on an array still throws");
  }
  // get_elements: the children without the empty lines and the comment lines
  {
    wsjcpp::WsjcppYaml yaml;
    loadYaml(yaml, "# the comment\n\na: 1\n\n# another comment\nb: 2\n", "the empty lines and the comments of a file");
    std::vector<wsjcpp::WsjcppYamlNode *> vElements = yaml.getRoot()->get_elements();
    check(
      vElements.size() == 2 && vElements[0]->getName() == "a" && vElements[1]->getName() == "b",
      "get_elements: the elements in the order of the document, without what the file had between them"
    );
  }
  // clone: a deep copy, a child of the node it is given
  {
    wsjcpp::WsjcppYaml yaml;
    loadYaml(yaml, "map:\n  a: 1\n  list:\n    - one\n    - two\n  b: \"quoted\"\n", "clone");
    wsjcpp::WsjcppYamlNode *pMap = yaml.getRoot()->getElement("map");
    wsjcpp::WsjcppYamlNode *pCopy = pMap->clone(yaml.getRoot());
    check(
      pCopy != pMap && pCopy->getParent() == yaml.getRoot() && pCopy->getKeys().size() == 3 &&
        pCopy->getElement("list")->getElement(1)->getValue() == "two" &&
        pCopy->getElement("b")->getValueQuotes() == WSJCPP_YAML_QUOTES_DOUBLE,
      "clone: the node with its children, their values and quotes"
    );
    pCopy->getElement("a")->setValue("changed");
    pCopy->getElement("list")->getElement(1)->setValue("changed too");
    check(
      pMap->getElement("a")->getValue() == "1" && pMap->getElement("list")->getElement(1)->getValue() == "two",
      "clone: a change of the copy does not touch the original"
    );
    yaml.getRoot()->setElement("copy", pCopy);
    std::string sWritten;
    std::string sError;
    bool bSaved = yaml.saveToString(sWritten, sError);
    check(
      bSaved && sWritten.find("map:\n  a: 1\n") != std::string::npos &&
        sWritten.find("copy:\n  a: changed\n  list:\n    - one\n    - changed too\n") != std::string::npos,
      "the copy is an element of the document now:\n" + sWritten
    );
  }
  // append_element_map and append_element_array
  {
    wsjcpp::WsjcppYaml yaml;
    loadYaml(yaml, "list:\n  - one\n", "append_element_map");
    wsjcpp::WsjcppYamlNode *pList = yaml.getRoot()->getElement("list");
    wsjcpp::WsjcppYamlNode *pItemMap = pList->append_element_map();
    pItemMap->setElementValue("name", "two");
    wsjcpp::WsjcppYamlNode *pItemArray = pList->append_element_array();
    pItemArray->appendElementValue("three");
    wsjcpp::WsjcppYamlNode *pItemEmpty = pList->append_element_map();
    check(
      pItemMap->getParent() == pList && pItemArray->getParent() == pList && pList->getLength() == 4 &&
        pItemEmpty->getKeys().empty(),
      "append_element_map and append_element_array: new items at the end of the array"
    );
    std::string sWritten;
    std::string sError;
    bool bSaved = yaml.saveToString(sWritten, sError);
    check(
      bSaved && sWritten == "list:\n  - one\n  - name: two\n  - - three\n  - {}\n", "written back:\n" + sWritten
    );
    bool bThrew = false;
    try {
      yaml.getRoot()->append_element_map();
    } catch (const std::runtime_error &) {
      bThrew = true;
    }
    check(bThrew, "append_element_map on a mapping throws");
  }
  // clear(): the document is empty, and can be filled again
  {
    wsjcpp::WsjcppYaml yaml;
    loadYaml(yaml, "a: 1\n", "clear");
    std::string sError;
    yaml.clear();
    check(
      yaml.getRoot() != NULL && yaml.getRoot()->isMap() && yaml.getRoot()->getKeys().empty(),
      "clear(): the root is an empty mapping"
    );
    bool bLoaded = yaml.loadFromString("again.yml", "b: 2\n", sError);
    check(
      bLoaded && !yaml.getRoot()->hasElement("a") && yaml.getRoot()->hasElement("b"),
      "after clear() a new document is read"
    );
  }
  return testResult();
}
