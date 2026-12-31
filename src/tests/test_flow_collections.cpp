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

Official Source Code: https://github.com/sea5kg/sea5kg-yaml
*/

// A collection in brackets (issues #17, #44): 'ports: ["6379"]', '{a: 1}', '[a, {b: 1}]',
// with the scalars plain, in single and in double quotes, and a mapping of one pair inside
// an array; in one line or over several lines of the file (PyYAML wraps a long one). It is
// read as an array (a mapping) with its elements, and written back the way it was written —
// until something in it is changed by code: then it is written the block way

#include <iostream>
#include <sea5kg_yaml.h>
#include <string>

#include "helpers.h"

// the whole document as the library writes it
static std::string textOf(sea5kg::yaml &yaml) {
  std::string sText;
  std::string sError;
  if (!yaml.save_to_string(sText, sError)) {
    check(false, "could not write the document: " + sError);
    return "<not written>";
  }
  return sText;
}

// the element i of the array pNode, or NULL
static sea5kg::yaml_node *item(sea5kg::yaml_node *pNode, int i) {
  return pNode != NULL && pNode->is_array() && i < pNode->get_length() ? pNode->get_element(i) : NULL;
}

// the value of the key of the mapping pNode, or NULL
static sea5kg::yaml_node *member(sea5kg::yaml_node *pNode, const char *sName) {
  return pNode != NULL && pNode->is_map() && pNode->has_element(sName) ? pNode->get_element(sName) : NULL;
}

static bool isValue(sea5kg::yaml_node *pNode, const char *sExpected) {
  return pNode != NULL && pNode->is_value() && pNode->get_value() == sExpected;
}

int main() {
  const std::string S_DOCUMENT = ""
                                 "ports: [\"6379\"]\n"
                                 "mixed: [1, 2.5, a, \"b, c\", 'it''s', null, ~, \"\", [x, y], {k: v}]\n"
                                 "map: {a: 1, \"b c\": [1, {d: e}], \"123\": str, nothing: , \"quoted\": \"q\"}\n"
                                 "pairs: [a: 1, b: 2]\n"
                                 "nested: [[1, 2], [3]]\n"
                                 "spaced: [ 1 , 2 ]\n"
                                 "trailing: [1, 2,]\n"
                                 "empty_list: []\n"
                                 "empty_map: {}\n"
                                 "commented: [1, 2]   # the ports of it\n"
                                 "items:\n"
                                 "  - [1, 2]\n"
                                 "  - {a: 1}\n";

  // read: the elements are there
  {
    sea5kg::yaml yaml;
    if (!loadYaml(yaml, S_DOCUMENT, "the document")) {
      return testResult();
    }
    sea5kg::yaml_node *pRoot = yaml.get_root();
    sea5kg::yaml_node *pPorts = member(pRoot, "ports");
    check(
      pPorts != NULL && pPorts->is_array() && pPorts->get_length() == 1,
      "'ports: [\"6379\"]' is an array of one element"
    );
    check(
      item(pPorts, 0) != NULL && item(pPorts, 0)->is_value() && item(pPorts, 0)->get_value() == "6379" &&
        item(pPorts, 0)->get_value_quotes() == sea5kg::SEA5KG_YAML_QUOTES_DOUBLE,
      "the element is the string \"6379\", with its quotes"
    );
    check(
      pPorts != NULL && pPorts->is_flow() && pPorts->flow_text() == "[\"6379\"]",
      "the node knows it was written in one line, and how"
    );
    check(yaml["ports"][0].val_str() == "6379" && yaml["ports"].size() == 1, "through the cursor");

    sea5kg::yaml_node *pMixed = member(pRoot, "mixed");
    check(pMixed != NULL && pMixed->is_array() && pMixed->get_length() == 10, "'mixed' is an array of 10 elements");
    check(
      isValue(item(pMixed, 0), "1") && isValue(item(pMixed, 1), "2.5") && isValue(item(pMixed, 2), "a"), "plain scalars"
    );
    check(
      isValue(item(pMixed, 3), "b, c") && item(pMixed, 3)->get_value_quotes() == sea5kg::SEA5KG_YAML_QUOTES_DOUBLE &&
        isValue(item(pMixed, 4), "it's") && item(pMixed, 4)->get_value_quotes() == sea5kg::SEA5KG_YAML_QUOTES_SINGLE,
      "a comma inside the double quotes, '' inside the single quotes"
    );
    check(
      item(pMixed, 5) != NULL && item(pMixed, 5)->is_null() && item(pMixed, 6) != NULL && item(pMixed, 6)->is_null(),
      "null and ~ are null"
    );
    check(
      isValue(item(pMixed, 7), "") && item(pMixed, 7)->get_value_quotes() == sea5kg::SEA5KG_YAML_QUOTES_DOUBLE,
      "\"\" is an empty string, not null"
    );
    check(
      item(pMixed, 8) != NULL && item(pMixed, 8)->is_array() && item(pMixed, 8)->get_length() == 2 &&
        isValue(item(item(pMixed, 8), 1), "y"),
      "an array in the array"
    );
    check(
      item(pMixed, 9) != NULL && item(pMixed, 9)->is_map() && isValue(member(item(pMixed, 9), "k"), "v") &&
        item(pMixed, 9)->is_flow() && item(pMixed, 9)->flow_text() == "{k: v}",
      "a mapping in the array, in one line too"
    );

    sea5kg::yaml_node *pMap = member(pRoot, "map");
    check(pMap != NULL && pMap->is_map() && pMap->get_keys().size() == 5, "'map' is a mapping of 5 elements");
    check(isValue(member(pMap, "a"), "1"), "a: 1");
    check(
      member(pMap, "b c") != NULL && member(pMap, "b c")->is_array() && member(pMap, "b c")->get_length() == 2 &&
        item(member(pMap, "b c"), 1) != NULL && item(member(pMap, "b c"), 1)->is_map() &&
        isValue(member(item(member(pMap, "b c"), 1), "d"), "e"),
      "a key with a space, in double quotes; an array with a mapping in it"
    );
    check(
      isValue(member(pMap, "123"), "str") && member(pMap, "123") != NULL &&
        member(pMap, "123")->get_name_quotes() == sea5kg::SEA5KG_YAML_QUOTES_DOUBLE,
      "a key that looks like a number keeps its quotes"
    );
    check(member(pMap, "nothing") != NULL && member(pMap, "nothing")->is_null(), "nothing after the colon is null");
    check(
      isValue(member(pMap, "quoted"), "q") && member(pMap, "quoted") != NULL &&
        member(pMap, "quoted")->get_name_quotes() == sea5kg::SEA5KG_YAML_QUOTES_DOUBLE,
      "a quoted key, a quoted value"
    );

    sea5kg::yaml_node *pPairs = member(pRoot, "pairs");
    check(
      pPairs != NULL && pPairs->is_array() && pPairs->get_length() == 2 && item(pPairs, 0) != NULL &&
        item(pPairs, 0)->is_map() && isValue(member(item(pPairs, 0), "a"), "1") &&
        isValue(member(item(pPairs, 1), "b"), "2"),
      "'[a: 1, b: 2]' is an array of two mappings"
    );
    sea5kg::yaml_node *pNested = member(pRoot, "nested");
    check(
      pNested != NULL && pNested->is_array() && item(pNested, 0) != NULL && item(pNested, 0)->is_array() &&
        item(pNested, 0)->get_length() == 2 && isValue(item(item(pNested, 0), 1), "2") && item(pNested, 1) != NULL &&
        item(pNested, 1)->is_array() && item(pNested, 1)->get_length() == 1,
      "'[[1, 2], [3]]'"
    );
    sea5kg::yaml_node *pTrailing = member(pRoot, "trailing");
    check(
      pTrailing != NULL && pTrailing->is_array() && pTrailing->get_length() == 2, "a comma before the closing bracket"
    );
    sea5kg::yaml_node *pSpaced = member(pRoot, "spaced");
    check(
      pSpaced != NULL && pSpaced->is_array() && pSpaced->get_length() == 2 && isValue(item(pSpaced, 0), "1"),
      "spaces around the elements"
    );
    check(
      member(pRoot, "empty_list") != NULL && member(pRoot, "empty_list")->is_array() &&
        member(pRoot, "empty_list")->get_length() == 0,
      "[] is an empty array"
    );
    check(
      member(pRoot, "empty_map") != NULL && member(pRoot, "empty_map")->is_map() &&
        member(pRoot, "empty_map")->get_keys().empty(),
      "{} is an empty mapping"
    );
    sea5kg::yaml_node *pItems = member(pRoot, "items");
    check(
      pItems != NULL && pItems->is_array() && item(pItems, 0) != NULL && item(pItems, 0)->is_array() &&
        item(pItems, 1) != NULL && item(pItems, 1)->is_map(),
      "a collection in one line as an item of an array"
    );
  }

  // written back: the way it was written, with the spaces and the comments
  {
    sea5kg::yaml yaml;
    loadYaml(yaml, S_DOCUMENT, "the document");
    std::string sText = textOf(yaml);
    check(sText == S_DOCUMENT, "a document with collections in one line is written back as it was:\n" + sText);
  }

  // the root of the document is a collection in one line
  {
    sea5kg::yaml yaml;
    std::string sError;
    bool bLoaded = yaml.load_from_string("root.yml", "[a, b]\n", sError);
    check(
      bLoaded && yaml.get_root()->is_array() && yaml.get_root()->get_length() == 2,
      "the root is an array in one line" + std::string(bLoaded ? "" : ": " + sError)
    );
    std::string sText = textOf(yaml);
    check(sText == "[a, b]\n", "written back as it was (got " + shown(sText) + ")");
    bLoaded = yaml.load_from_string("root.yml", "--- {a: 1}\n", sError);
    check(
      bLoaded && yaml.get_root()->is_map() && yaml.get_root()->has_element("a"),
      "the root is a mapping in one line, after '---'"
    );
    sText = textOf(yaml);
    check(sText == "---\n{a: 1}\n", "written back with its marker (got " + shown(sText) + ")");
  }

  // changed by code: the block way, the values keep their quotes
  {
    sea5kg::yaml yaml;
    loadYaml(yaml, "ports: [\"6379\"]\nkeep: [1]\n", "a document");
    sea5kg::yaml_node *pPorts = yaml.get_root()->get_element("ports");
    pPorts->append_element_value("6380");
    check(!pPorts->is_flow(), "changed: the node is not written in one line any more");
    std::string sText = textOf(yaml);
    check(
      sText == "ports:\n  - \"6379\"\n  - \"6380\"\nkeep: [1]\n",
      "an element added by code: the array is written the block way, the rest as it was:\n" + sText
    );
    check(
      yaml.get_root()->get_element("keep") != NULL && yaml.get_root()->get_element("keep")->is_flow(),
      "the other collection in one line is not touched"
    );
  }
  {
    sea5kg::yaml yaml;
    loadYaml(yaml, "map: {a: 1, b: [x, y]}\n", "a document");
    yaml["map"]["a"].val(2);
    std::string sText = textOf(yaml);
    check(sText == "map:\n  a: 2\n  b: [x, y]\n", "a value changed inside a mapping in one line:\n" + sText);
  }
  {
    sea5kg::yaml yaml;
    loadYaml(yaml, "outer: [{a: 1}, [2]]\n", "a document");
    yaml["outer"][0]["a"].val(3);
    std::string sText = textOf(yaml);
    check(
      sText == "outer:\n  - a: 3\n  - [2]\n",
      "a change inside a collection in one line that is inside another one: the outer is written the block way, "
      "the untouched inner one as it was:\n" +
        sText
    );
  }
  {
    // a key renamed, an element removed
    sea5kg::yaml yaml;
    loadYaml(yaml, "map: {\"old\": 1}\nlist: [a, b]\n", "a document");
    yaml.get_root()->get_element("map")->get_element("old")->set_name("new");
    yaml.get_root()->get_element("list")->remove_element(0);
    std::string sText = textOf(yaml);
    check(sText == "map:\n  new: 1\nlist:\n  - b\n", "a key renamed, an element removed:\n" + sText);
  }
  {
    // a clone keeps the text and the state
    sea5kg::yaml yaml;
    loadYaml(yaml, "list: [a, b]\n", "a document");
    sea5kg::yaml_node *pCopy = yaml.get_root()->get_element("list")->clone(NULL);
    check(
      pCopy->is_flow() && pCopy->flow_text() == "[a, b]" && pCopy->get_length() == 2,
      "a clone of a collection in one line"
    );
    pCopy->append_element_value("c");
    // the clone is written the block way (the indents of the items are the ones of the file it was read from)
    check(
      !pCopy->is_flow() && pCopy->get_length() == 3 && pCopy->toString().find("- c") != std::string::npos,
      "changed in the clone:\n" + pCopy->toString()
    );
  }
  {
    // what is made by code that looks like a collection in one line is a string, in quotes
    sea5kg::yaml yaml;
    yaml.get_root()->set_element_value("x", "[a]");
    std::string sText = textOf(yaml);
    check(sText == "x: \"[a]\"\n", "a string that looks like a collection in one line (got " + shown(sText) + ")");
  }

  // over several lines of the file (PyYAML wraps a long collection past 80 columns): a line
  // break is a space outside the scalars and inside a plain one, a comment may stand between
  // the elements; written back the way it was written
  {
    const std::string S_WRAPPED =
      ""
      "{game: {id: test, name: Test First Game, start: '2023-11-12 16:00:00', end: '2030-11-12\n"
      "    22:00:00', coffee_break_start: '2023-11-12 20:00:00', coffee_break_end: '2023-11-12\n"
      "    21:00:00', flag_timelive_in_min: 1, basic_costs_stolen_flag_in_points: 1, cost_defence_flag_in_points: "
      "1.0},\n"
      "  scoreboard: {port: 8080, htmlfolder: ./html, random: false}, checkers: [{id: test_service1,\n"
      "    service_name: Service1, enabled: true, script_path: ./checker.py, script_wait_in_sec: 5,\n"
      "    time_sleep_between_run_scripts_in_sec: 15}], teams: [{id: t01, name: 'Team #1',\n"
      "    active: true, logo: ./html/images/teams/team01.png, ip_address: 127.0.1.1},\n"
      "    {id: t02, name: 'Team #2', active: true, logo: ./html/images/teams/team02.png,\n"
      "    ip_address: 127.0.2.1}, {id: t03, name: 'Team #3', active: true, logo: ./html/images/teams/team03.png,\n"
      "    ip_address: 127.0.3.1}]}\n";
    sea5kg::yaml yaml;
    std::string sError;
    bool bLoaded = yaml.load_from_string("game.yml", S_WRAPPED, sError);
    check(bLoaded, "the document of issue #44, as yaml.dump wraps it, is read: " + sError);
    if (bLoaded) {
      sea5kg::yaml_node *pRoot = yaml.get_root();
      check(pRoot->is_map() && pRoot->is_flow(), "the root is a mapping in brackets, over several lines");
      sea5kg::yaml_node *pGame = pRoot->get_element("game");
      check(
        pGame != NULL && pGame->is_map() && pGame->get_element("end") != NULL &&
          pGame->get_element("end")->get_value() == "2030-11-12 22:00:00",
        "a single quoted scalar that goes over two lines is one (got '" +
          (pGame != NULL && pGame->get_element("end") != NULL ? pGame->get_element("end")->get_value() : "<none>") +
          "')"
      );
      check(
        pGame != NULL && pGame->get_element("cost_defence_flag_in_points") != NULL &&
          pGame->get_element("cost_defence_flag_in_points")->get_value() == "1.0",
        "the last pair of the first line is read"
      );
      sea5kg::yaml_node *pTeams = pRoot->get_element("teams");
      check(
        pTeams != NULL && pTeams->is_array() && pTeams->get_length() == 3 &&
          pTeams->get_element(2)->get_element("ip_address")->get_value() == "127.0.3.1",
        "the array of the mappings in brackets: three teams"
      );
      check(
        pRoot->get_element("checkers") != NULL && pRoot->get_element("checkers")->get_element(0) != NULL &&
          pRoot->get_element("checkers")->get_element(0)->get_element("script_wait_in_sec")->is_int64(),
        "the array of one mapping in brackets"
      );
      std::string sText = textOf(yaml);
      check(sText == S_WRAPPED, "written back as it was:\n" + sText);
    }
  }
  {
    sea5kg::yaml yaml;
    std::string sDocument = ""
                            "b: 0\n"
                            "a: [1, # one\n"
                            "    2,   # two\n"
                            "   'three\n"
                            "        four', one\n"
                            "   two]   # the end\n"
                            "c: {x: 1,\n"
                            "    y: [2,\n"
                            "        3]}\n"
                            "items:\n"
                            "  - {k: v,\n"
                            "     l: w}\n"
                            "  - x\n";
    if (loadYaml(yaml, sDocument, "collections in brackets over several lines")) {
      sea5kg::yaml_node *pA = yaml.get_root()->get_element("a");
      check(pA != NULL && pA->is_array() && pA->get_length() == 4, "'a' is an array of 4 elements");
      check(
        isValue(item(pA, 0), "1") && isValue(item(pA, 1), "2") && isValue(item(pA, 2), "three four") &&
          isValue(item(pA, 3), "one two"),
        "the comments between the elements are passed over; a scalar in quotes over two lines and a plain one are one "
        "line"
      );
      check(pA != NULL && pA->get_comment() == "the end", "the comment after the collection, on its last line");
      sea5kg::yaml_node *pY = yaml.get_root()->get_element("c")->get_element("y");
      check(
        pY != NULL && pY->is_array() && pY->get_length() == 2 && isValue(item(pY, 1), "3"),
        "a collection in brackets inside one, over the lines"
      );
      check(
        yaml["items"][0]["l"].val_str() == "w" && yaml["items"][1].val_str() == "x",
        "an item of an array, in brackets over two lines"
      );
      std::string sText = textOf(yaml);
      check(sText == sDocument, "written back as it was:\n" + sText);
      // changed by code: the block way
      yaml.get_root()->get_element("a")->append_element_value("five");
      std::string sChanged = textOf(yaml);
      check(
        sChanged.find("a:   # the end\n  - 1\n  - 2\n  - 'three four'\n  - one two\n  - five\n") != std::string::npos &&
          sChanged.find("c: {x: 1,\n    y: [2,\n        3]}\n") != std::string::npos,
        "changed by code: the collection is written the block way, the others as they were:\n" + sChanged
      );
    }
  }
  {
    // what is not closed is an error that names the line the collection begins on
    sea5kg::yaml yaml;
    std::string sError;
    bool bLoaded = yaml.load_from_string("open.yml", "b: 0\na: [1,\n   2,\n   3\n", sError);
    check(
      !bLoaded && sError.find("line 2") != std::string::npos && sError.find("not closed") != std::string::npos,
      "a collection in brackets that is never closed (got: " + sError + ")"
    );
    bLoaded = yaml.load_from_string("open.yml", "a: {b: 1,\n c: ['x\n", sError);
    check(
      !bLoaded && sError.find("line 1") != std::string::npos && sError.find("not closed") != std::string::npos,
      "a quoted scalar in brackets that is never closed (got: " + sError + ")"
    );
  }

  // the errors name the line
  {
    struct Case {
      const char *sDocument;
      const char *sWhat;
    };
    Case aCases[] = {
      {"a: [1, 2\n", "not closed"},
      {"a: {a: 1\n", "not closed"},
      {"a: [1, 2]]\n", "a text stands after"},
      {"? [a, b]\n: value\n", "as a key"},
      {"[a, b]: 1\n", "a text stands after"},
      {"a: {a 1}\n", "expected ': value'"},
      {"a: {a: 1, a: 2}\n", "already there"},
      {"a: {a: 1, \"a\": 2}\n", "already there"},
      {"a: [1] text\n", "a text stands after"},
      {"a: {a: 1} text\n", "a text stands after"},
      {"a: [\"unclosed]\n", "not closed"},
      {"a: ['unclosed]\n", "not closed"},
      {"a: [1, # a comment\n", "not closed"},
      {"a: {[1]: x}\n", "must be a scalar"},
      {"a: [a: 1\n", "not closed"},
    };
    for (unsigned int i = 0; i < sizeof(aCases) / sizeof(aCases[0]); i++) {
      sea5kg::yaml yaml;
      std::string sError;
      bool bLoaded = yaml.load_from_string("flow.yml", aCases[i].sDocument, sError);
      check(
        !bLoaded,
        std::string("the document '") + shown(aCases[i].sDocument) + "' is not read (got " + shown(sError) + ")"
      );
      bool bLineNamed = sError.find("line 1") != std::string::npos || sError.find("line 2") != std::string::npos;
      check(bLineNamed, std::string("the error names the line: ") + sError);
      check(
        sError.find(aCases[i].sWhat) != std::string::npos,
        std::string("the error says '") + aCases[i].sWhat + "' (got " + shown(sError) + ")"
      );
    }
  }

  // the layer of values: a collection in one line is an array (a mapping), written the block way
  {
    sea5kg::yaml_value root;
    std::string sError;
    bool bParsed = sea5kg::parse("ports: [\"6379\"]\nmap: {a: 1, b: [x]}\n", root, sError);
    check(
      bParsed && root.find("ports") != NULL && root.find("ports")->is_sequence() &&
        root.find("ports")->seq.size() == 1 && root.find("ports")->seq[0].quoted &&
        root.find("ports")->seq[0].scalar == "6379",
      "parse: the array in one line"
    );
    check(
      root.find("map") != NULL && root.find("map")->is_map() && root.find("map")->find("b") != NULL &&
        root.find("map")->find("b")->is_sequence(),
      "parse: the mapping in one line"
    );
    std::string sText = sea5kg::to_string(root);
    check(
      sText == "\"ports\":\n- \"6379\"\n\"map\":\n  \"a\": 1\n  \"b\":\n  - x\n",
      "to_string writes the block way:\n" + sText
    );
  }

  return testResult();
}
