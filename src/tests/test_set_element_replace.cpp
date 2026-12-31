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

// A document is made and changed by code: set_element adds an element to a mapping, or replaces
// the one the mapping has under the name, and gives the element its name; find_element looks
// an element up without throwing; get_elements are the children without the empty lines;
// clone is a deep copy; append_element_map and append_element_array add an item to an array;
// clear() leaves an empty document

#include <iostream>
#include <string>
#include <sea5kg_yaml.h>

#include "helpers.h"

using sea5kg::SEA5KG_YAML_NODE_VALUE;
using sea5kg::SEA5KG_YAML_QUOTES_DOUBLE;
using sea5kg::SEA5KG_YAML_QUOTES_SINGLE;

// a value node with a name, not attached to anything yet
static sea5kg::yaml_node *makeValue(const std::string &sName, const std::string &sValue) {
  sea5kg::yaml_place_in_file pl;
  sea5kg::yaml_node *pNode = new sea5kg::yaml_node(NULL, NULL, pl, SEA5KG_YAML_NODE_VALUE);
  pNode->set_name(sName);
  pNode->set_value(sValue);
  return pNode;
}

int main() {
  // set_element adds, and replaces; the element gets its name and its parent
  {
    sea5kg::yaml yaml;
    sea5kg::yaml_node *pRoot = yaml.get_root();
    sea5kg::yaml_node *pFirst = makeValue("", "one"); // made without a name
    bool bSet = pRoot->set_element("a", pFirst);
    check(
      bSet && pFirst->get_name() == "a" && pFirst->get_parent() == pRoot,
      "set_element gives the element its name and makes the map its parent"
    );
    pRoot->set_element("b", makeValue("b", "two"));
    pRoot->set_element("c", makeValue("c", "three"));
    sea5kg::yaml_node *pSecond = makeValue("a", "ONE");
    bSet = pRoot->set_element("a", pSecond);
    check(
      bSet && pRoot->get_element("a") == pSecond && pRoot->get_keys().size() == 3,
      "set_element replaces the element the map has under the name"
    );
    std::vector<std::string> vKeys = pRoot->get_keys();
    check(
      vKeys.size() == 3 && vKeys[0] == "a" && vKeys[1] == "b" && vKeys[2] == "c",
      "the replaced element stays on its place"
    );
    std::string sWritten;
    std::string sError;
    bool bSaved = yaml.save_to_string(sWritten, sError);
    check(bSaved && sWritten == "a: ONE\nb: two\nc: three\n", "written back:\n" + sWritten);
  }
  // the quotes of the name are kept when the element was made with its name in quotes
  {
    sea5kg::yaml yaml;
    sea5kg::yaml_place_in_file pl;
    sea5kg::yaml_node *pNode = new sea5kg::yaml_node(NULL, NULL, pl, SEA5KG_YAML_NODE_VALUE);
    pNode->set_name("it's", SEA5KG_YAML_QUOTES_SINGLE);
    pNode->set_value("x");
    yaml.get_root()->set_element("it's", pNode);
    check(pNode->get_name_quotes() == SEA5KG_YAML_QUOTES_SINGLE, "set_element keeps the quotes the element was made with");
  }
  // the index of the map: after a removal, after a rename
  {
    sea5kg::yaml yaml;
    loadYaml(yaml, "a: 1\nb: 2\nc: 3\nd: 4\n", "four elements");
    if (g_nFailedChecks > 0) {
      return testResult();
    }
    sea5kg::yaml_node *pRoot = yaml.get_root();
    check(
      pRoot->remove_element("b") && !pRoot->remove_element("no-such") && pRoot->get_keys().size() == 3,
      "remove_element removes, and says there is no such element"
    );
    check(
      pRoot->get_element("c")->get_value() == "3" && pRoot->get_element("d")->get_value() == "4" && !pRoot->has_element("b"),
      "the elements after the removed one are found under their names"
    );
    pRoot->get_element("c")->set_name("renamed");
    check(
      !pRoot->has_element("c") && pRoot->get_element("renamed")->get_value() == "3",
      "a renamed element is found under its new name only"
    );
    pRoot->get_element("d")->set_name("d", SEA5KG_YAML_QUOTES_DOUBLE);
    check(pRoot->has_element("d"), "the same name in other quotes: the element is found");
  }
  // find_element does not throw
  {
    sea5kg::yaml yaml;
    loadYaml(yaml, "a: 1\nlist:\n  - one\n", "find_element");
    sea5kg::yaml_node *pRoot = yaml.get_root();
    check(pRoot->find_element("a") == pRoot->get_element("a"), "find_element: the element");
    check(pRoot->find_element("no-such") == NULL, "find_element: NULL when there is no such element");
    check(
      pRoot->get_element("list")->find_element("one") == NULL && pRoot->get_element("a")->find_element("a") == NULL,
      "find_element: NULL for an array and for a value (get_element throws there)"
    );
    bool bThrew = false;
    try {
      pRoot->get_element("list")->get_element("one");
    } catch (const std::runtime_error &) {
      bThrew = true;
    }
    check(bThrew, "get_element on an array still throws");
  }
  // get_elements: the children without the empty lines and the comment lines
  {
    sea5kg::yaml yaml;
    loadYaml(yaml, "# the comment\n\na: 1\n\n# another comment\nb: 2\n", "the empty lines and the comments of a file");
    std::vector<sea5kg::yaml_node *> vElements = yaml.get_root()->get_elements();
    check(
      vElements.size() == 2 && vElements[0]->get_name() == "a" && vElements[1]->get_name() == "b",
      "get_elements: the elements in the order of the document, without what the file had between them"
    );
  }
  // clone: a deep copy, a child of the node it is given
  {
    sea5kg::yaml yaml;
    loadYaml(yaml, "map:\n  a: 1\n  list:\n    - one\n    - two\n  b: \"quoted\"\n", "clone");
    sea5kg::yaml_node *pMap = yaml.get_root()->get_element("map");
    sea5kg::yaml_node *pCopy = pMap->clone(yaml.get_root());
    check(
      pCopy != pMap && pCopy->get_parent() == yaml.get_root() && pCopy->get_keys().size() == 3 &&
        pCopy->get_element("list")->get_element(1)->get_value() == "two" &&
        pCopy->get_element("b")->get_value_quotes() == SEA5KG_YAML_QUOTES_DOUBLE,
      "clone: the node with its children, their values and quotes"
    );
    pCopy->get_element("a")->set_value("changed");
    pCopy->get_element("list")->get_element(1)->set_value("changed too");
    check(
      pMap->get_element("a")->get_value() == "1" && pMap->get_element("list")->get_element(1)->get_value() == "two",
      "clone: a change of the copy does not touch the original"
    );
    yaml.get_root()->set_element("copy", pCopy);
    std::string sWritten;
    std::string sError;
    bool bSaved = yaml.save_to_string(sWritten, sError);
    check(
      bSaved && sWritten.find("map:\n  a: 1\n") != std::string::npos &&
        sWritten.find("copy:\n  a: changed\n  list:\n    - one\n    - changed too\n") != std::string::npos,
      "the copy is an element of the document now:\n" + sWritten
    );
  }
  // append_element_map and append_element_array
  {
    sea5kg::yaml yaml;
    loadYaml(yaml, "list:\n  - one\n", "append_element_map");
    sea5kg::yaml_node *pList = yaml.get_root()->get_element("list");
    sea5kg::yaml_node *pItemMap = pList->append_element_map();
    pItemMap->set_element_value("name", "two");
    sea5kg::yaml_node *pItemArray = pList->append_element_array();
    pItemArray->append_element_value("three");
    sea5kg::yaml_node *pItemEmpty = pList->append_element_map();
    check(
      pItemMap->get_parent() == pList && pItemArray->get_parent() == pList && pList->get_length() == 4 &&
        pItemEmpty->get_keys().empty(),
      "append_element_map and append_element_array: new items at the end of the array"
    );
    std::string sWritten;
    std::string sError;
    bool bSaved = yaml.save_to_string(sWritten, sError);
    check(
      bSaved && sWritten == "list:\n  - one\n  - name: two\n  - - three\n  - {}\n", "written back:\n" + sWritten
    );
    bool bThrew = false;
    try {
      yaml.get_root()->append_element_map();
    } catch (const std::runtime_error &) {
      bThrew = true;
    }
    check(bThrew, "append_element_map on a mapping throws");
  }
  // clear(): the document is empty, and can be filled again
  {
    sea5kg::yaml yaml;
    loadYaml(yaml, "a: 1\n", "clear");
    std::string sError;
    yaml.clear();
    check(
      yaml.get_root() != NULL && yaml.get_root()->is_map() && yaml.get_root()->get_keys().empty(),
      "clear(): the root is an empty mapping"
    );
    bool bLoaded = yaml.load_from_string("again.yml", "b: 2\n", sError);
    check(
      bLoaded && !yaml.get_root()->has_element("a") && yaml.get_root()->has_element("b"),
      "after clear() a new document is read"
    );
  }
  return testResult();
}
