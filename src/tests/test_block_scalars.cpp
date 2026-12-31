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

// A block scalar (issue #6): '|' keeps the line breaks of the block, '>' folds them into
// spaces; '-' / '+' is the chomping (a digit the indentation). The values are the ones PyYAML
// reads in the same files. A block scalar is written back the way it was written — until its
// value is set by code: then it is a double quoted scalar, like any value with a line break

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

struct Case {
  const char *sName;
  const char *sDocument;
  const char *sValue; // what PyYAML reads in it
};

static const Case CASES[] = {
  {"literal", "a: |\n  l1\n  l2\n", "l1\nl2\n"},
  {"folded", "a: >\n  l1\n  l2\n", "l1 l2\n"},
  {"strip", "a: |-\n  l1\n  l2\n", "l1\nl2"},
  {"keep", "a: |+\n  l1\n  l2\n\n", "l1\nl2\n\n"},
  {"folded strip", "a: >-\n  l1\n  l2\n", "l1 l2"},
  {"folded keep", "a: >+\n  l1\n  l2\n\n\n", "l1 l2\n\n\n"},
  {"chomp then digit", "a: >-2\n   x\n", " x"},
  {"digit then chomp", "a: |2-\n   x\n", " x"},
  {"indent indicator", "a: |2\n   x\n", " x\n"},
  {"clip with trailing blanks", "a: |\n  l1\n\n\n", "l1\n"},
  {"keep one trailing", "a: |+\n  l1\n\n", "l1\n\n"},
  {"blank inside literal", "a: |\n  l1\n\n  l2\n", "l1\n\nl2\n"},
  {"blank inside folded", "a: >\n  l1\n\n  l2\n", "l1\nl2\n"},
  {"leading blank literal", "a: |\n\n  l1\n", "\nl1\n"},
  {"leading blank folded", "a: >\n\n  l1\n", "\nl1\n"},
  {"more indented folded", "a: >\n  l1\n    more\n  l2\n", "l1\n  more\nl2\n"},
  {"more indented literal", "a: |\n  l1\n    more\n  l2\n", "l1\n  more\nl2\n"},
  {"more indented last folded", "a: >\n  l1\n    more\n", "l1\n  more\n"},
  {"empty block", "a: |\nb: 1\n", ""},
  {"empty block folded", "a: >\nb: 1\n", ""},
  {"blank only keep", "a: |+\n\n\nb: 1\n", "\n\n"},
  {"blank only clip", "a: |\n\n\nb: 1\n", ""},
  {"blank only strip", "a: |-\n\n\nb: 1\n", ""},
  {"spaces beyond the indent kept", "a: |\n  x\n    \n  y\n", "x\n  \ny\n"},
  {"a shorter line of spaces is blank", "a: |\n  x\n \n", "x\n"},
  {"comment on the header", "a: | # the text\n  l1\nb: 1\n", "l1\n"},
  {"tab in the text", "a: |\n  l1\tl2\n", "l1\tl2\n"},
  {"non ascii",
   "a: |\n  \xD0\x9F\xD1\x80\xD0\xB8\xD0\xB2\xD0\xB5\xD1\x82\n",
   "\xD0\x9F\xD1\x80\xD0\xB8\xD0\xB2\xD0\xB5\xD1\x82\n"},
  {"then a less indented key", "a: |\n  l1\n  l2\nb: 2\n", "l1\nl2\n"},
  {"the end of the document", "a: |\n  x\n...\n", "x\n"},
};

static const Case ARRAY_CASES[] = {
  {"an item of an array", "l:\n  - |\n    x\n    y\n  - z\n", "x\ny\n"},
  {"an item, folded", "l:\n  - >\n    x\n    y\n  - z\n", "x y\n"},
  {"an item with the indicator", "l:\n  - |2\n     x\n", " x\n"},
  {"the last item with blank lines kept", "l:\n  - z\n  - |+\n    x\n\n\n", "x\n\n\n"},
};

static const Case NESTED_CASES[] = {
  {"a nested mapping", "m:\n  k: |\n    x\n      y\n  n: 1\n", "x\n  y\n"},
  {"deeply nested", "m:\n  n:\n    k: >-\n      x\n      y\n", "x y"},
  {"the indicator in a nested mapping", "m:\n  k: |2\n     x\n", " x\n"},
  {"the last of a nested mapping, blank lines kept", "m:\n  k: |+\n    l1\n\n", "l1\n\n"},
  {"the last of the document, blank lines kept", "m:\n  k: |+\n    x\n\n", "x\n\n"},
};

int main() {
  int nCases = sizeof(CASES) / sizeof(CASES[0]);
  // every case: the value, and the document written back as it was
  for (int i = 0; i < nCases; i++) {
    const Case &c = CASES[i];
    sea5kg::yaml yaml;
    std::string sError;
    bool bLoaded = yaml.load_from_string("block.yml", c.sDocument, sError);
    check(bLoaded, std::string(c.sName) + ": read (" + sError + ")");
    if (!bLoaded) {
      continue;
    }
    sea5kg::yaml_node *pA = yaml.get_root()->get_element("a");
    check(
      pA != NULL && pA->is_value() && pA->is_block() && pA->get_value() == c.sValue,
      std::string(c.sName) + ": the value (got '" + shown(pA != NULL ? pA->get_value() : "<none>") + "', expected '" +
        shown(c.sValue) + "')"
    );
    check(pA != NULL && !pA->is_null(), std::string(c.sName) + ": a block scalar is a string, not null");
    std::string sText = textOf(yaml);
    check(sText == c.sDocument, std::string(c.sName) + ": written back as it was:\n" + sText);
  }
  for (int i = 0; i < 4; i++) {
    const Case &c = ARRAY_CASES[i];
    sea5kg::yaml yaml;
    std::string sError;
    bool bLoaded = yaml.load_from_string("block.yml", c.sDocument, sError);
    check(bLoaded, std::string(c.sName) + ": read (" + sError + ")");
    if (!bLoaded) {
      continue;
    }
    sea5kg::yaml_node *pItem = yaml.get_root()->get_element("l")->get_element(i == 3 ? 1 : 0);
    check(
      pItem != NULL && pItem->get_value() == c.sValue,
      std::string(c.sName) + ": the value (got '" + shown(pItem != NULL ? pItem->get_value() : "<none>") + "')"
    );
    std::string sText = textOf(yaml);
    check(sText == c.sDocument, std::string(c.sName) + ": written back as it was:\n" + sText);
  }
  for (int i = 0; i < 5; i++) {
    const Case &c = NESTED_CASES[i];
    sea5kg::yaml yaml;
    std::string sError;
    bool bLoaded = yaml.load_from_string("block.yml", c.sDocument, sError);
    check(bLoaded, std::string(c.sName) + ": read (" + sError + ")");
    if (!bLoaded) {
      continue;
    }
    sea5kg::yaml_cursor k = (i == 1) ? yaml["m"]["n"]["k"] : yaml["m"]["k"];
    check(
      k.val_str() == c.sValue,
      std::string(c.sName) + ": the value through the cursor (got '" + shown(k.val_str()) + "')"
    );
    std::string sText = textOf(yaml);
    check(sText == c.sDocument, std::string(c.sName) + ": written back as it was:\n" + sText);
  }

  // the root of the document is a block scalar
  {
    sea5kg::yaml yaml;
    std::string sError;
    bool bLoaded = yaml.load_from_string("root.yml", "|\n  l1\n  l2\n", sError);
    check(
      bLoaded && yaml.get_root()->is_value() && yaml.get_root()->get_value() == "l1\nl2\n",
      "the root is a block scalar" + std::string(bLoaded ? "" : ": " + sError)
    );
    std::string sText = textOf(yaml);
    check(sText == "|\n  l1\n  l2\n", "written back as it was (got " + shown(sText) + ")");
    bLoaded = yaml.load_from_string("root.yml", "|+\n  l1\n\n", sError);
    check(bLoaded && yaml.get_root()->get_value() == "l1\n\n", "the root, with the blank line kept");
    sText = textOf(yaml);
    check(sText == "|+\n  l1\n\n", "written back as it was (got " + shown(sText) + ")");
  }

  // the value set by code: a double quoted scalar, like any value with a line break
  {
    sea5kg::yaml yaml;
    loadYaml(yaml, "a: |\n  l1\n  l2\nb: 1\n", "a document");
    yaml["a"].val(std::string("new\nvalue"));
    sea5kg::yaml_node *pA = yaml.get_root()->get_element("a");
    check(
      pA->is_value() && !pA->is_block() && pA->get_value() == "new\nvalue",
      "the value is set by code: not a block scalar any more"
    );
    check(pA->get_value_quotes() == sea5kg::SEA5KG_YAML_QUOTES_DOUBLE, "and it is written in double quotes");
    std::string sText = textOf(yaml);
    check(sText == "a: \"new\\nvalue\"\nb: 1\n", "a double quoted scalar:\n" + sText);
    // the same through the node
    loadYaml(yaml, "a: |\n  l1\nb: 1\n", "a document");
    yaml.get_root()->get_element("a")->set_value("x");
    sText = textOf(yaml);
    check(sText == "a: x\nb: 1\n", "set_value: a plain value now:\n" + sText);
  }

  // the layer of values: a block scalar is a string (written in double quotes by to_string)
  {
    sea5kg::yaml_value root;
    std::string sError;
    bool bParsed = sea5kg::parse("a: |\n  l1\n  l2\nempty: |\nb: 1\n", root, sError);
    check(
      bParsed && root.find("a") != NULL && root.find("a")->is_scalar() && root.find("a")->scalar == "l1\nl2\n",
      "parse: the value of a block scalar"
    );
    check(root.find("a") != NULL && root.find("a")->quoted, "parse: it is a string");
    check(
      root.find("empty") != NULL && root.find("empty")->is_scalar() && !root.find("empty")->is_null(),
      "parse: an empty block scalar is a string, not null"
    );
    long long nB = 0;
    check(root.find("b") != NULL && root.find("b")->to_long_long(nB) && nB == 1, "parse: the rest of the document");
    std::string sText = sea5kg::to_string(root);
    check(sText == "\"a\": \"l1\\nl2\\n\"\n\"empty\": \"\"\n\"b\": 1\n", "to_string: in double quotes:\n" + sText);
  }

  // the errors name the line
  {
    struct Bad {
      const char *sDocument;
      const char *sWhat;
    };
    Bad aBad[] = {
      {"a: |x\n  text\n", "is not a block scalar header"},
      {"a: >2--\n  text\n", "is not a block scalar header"},
      {"a: |0\n  text\n", "is not a block scalar header"},
      {"a: | text\n", "a text stands after the header of a block scalar"},
    };
    for (unsigned int i = 0; i < sizeof(aBad) / sizeof(aBad[0]); i++) {
      sea5kg::yaml yaml;
      std::string sError;
      bool bLoaded = yaml.load_from_string("block.yml", aBad[i].sDocument, sError);
      check(
        !bLoaded, std::string("the document '") + shown(aBad[i].sDocument) + "' is not read (got " + shown(sError) + ")"
      );
      check(sError.find("line ") != std::string::npos, std::string("the error names the line: ") + sError);
      check(
        sError.find(aBad[i].sWhat) != std::string::npos,
        std::string("the error says '") + aBad[i].sWhat + "' (got " + shown(sError) + ")"
      );
    }
  }

  return testResult();
}
