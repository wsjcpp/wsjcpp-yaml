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
LIABILITY, WHETHER IN AN ACTION, CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

Official Source Code: https://github.com/sea5kg/sea5kg-yaml
*/

// The cursor makes the element that is not there yet (issue #40): yaml["n1"].val("n0") adds
// n1 to the document, yaml["m"]["n1"].val("n0") makes the mapping m on the way, and
// yaml["arr"][0].val("n0") makes the array. Until a value is set, nothing is made

#include <iostream>
#include <string>
#include <sea5kg_yaml.h>

#include "helpers.h"

// the whole document as the library writes it
static std::string textOf(wsjcpp::WsjcppYaml &yaml) {
  std::string sText;
  std::string sError;
  if (!yaml.saveToString(sText, sError)) {
    check(false, "could not write the document: " + sError);
    return "<not written>";
  }
  return sText;
}

int main() {
  // an empty document: the elements are made by the values set through the cursor
  {
    wsjcpp::WsjcppYaml yaml;
    yaml["n1"].val("n0");
    check(
      yaml.getRoot()->hasElement("n1") && yaml.getRoot()->getElement("n1")->getValue() == "n0",
      "yaml[\"n1\"].val(\"n0\") makes the element"
    );
    yaml["n2"] = "x";
    yaml["n3"] = 5;
    yaml["n4"].val(1.5f);
    yaml["n5"].val(true);
    yaml["n6"] = std::string("1234"); // a string: in quotes
    yaml["n7"].val(std::string("null"));
    yaml["n8"].val(2.0);
    std::string sExpected = ""
                            "n1: n0\n"
                            "n2: x\n"
                            "n3: 5\n"
                            "n4: 1.5\n"
                            "n5: yes\n"
                            "n6: \"1234\"\n"
                            "n7: \"null\"\n"
                            "n8: 2.0\n";
    std::string sText = textOf(yaml);
    check(sText == sExpected, "the elements made by the cursor, as they are written:\n" + sText);
  }

  // deeper: the mappings and the arrays on the way are made too
  {
    wsjcpp::WsjcppYaml yaml;
    yaml["m"]["n1"].val("n0");
    yaml["m"]["n2"]["deep"].val(7);
    yaml["arr"][0].val("a");
    yaml["arr"][1] = "b";
    yaml["list"][0]["name"].val("x");
    yaml["list"][1]["name"] = "zed";
    yaml["list"][2][0] = "in";
    std::string sExpected = ""
                            "m:\n"
                            "  n1: n0\n"
                            "  n2:\n"
                            "    deep: 7\n"
                            "arr:\n"
                            "  - a\n"
                            "  - b\n"
                            "list:\n"
                            "  - name: x\n"
                            "  - name: zed\n"
                            "  - - in\n";
    std::string sText = textOf(yaml);
    check(sText == sExpected, "the mappings and the arrays made on the way:\n" + sText);
    // the elements are there now, and a cursor found the way to them
    check(
      yaml["m"]["n2"]["deep"].valInt() == 7 && yaml["arr"][1].valStr() == "b" && yaml["list"][2][0].valStr() == "in" &&
        yaml["list"].size() == 3,
      "what was made is read through the cursor"
    );
    // an item that is not the next one is not made
    yaml["arr"][5] = "far";
    check(yaml["arr"].size() == 2, "an item far beyond the array is not made");
  }

  // until a value is set, nothing is made: the cursor of an element that is not there is null
  {
    wsjcpp::WsjcppYaml yaml;
    yaml.getRoot()->setElementValue("a", "1");
    check(
      yaml["missing"].isNull() && !yaml["missing"].isUndefined() && yaml["missing"].node() == NULL,
      "the cursor of an element that is not there is null"
    );
    wsjcpp::WsjcppYamlCursor cursor = yaml["missing"];
    check(cursor.isNull() && cursor.valStr() == "", "kept as it is, the cursor is still null");
    check(!yaml.getRoot()->hasElement("missing"), "and the element is not made");
    check(yaml["a"]["x"].isNull() && !yaml["a"].isMap(), "under a value there is no element: the cursor is null");
  }

  // in a document read from a file: the new elements go to the end, and what has nothing
  // after the colon takes them in
  {
    wsjcpp::WsjcppYaml yaml;
    if (loadYaml(yaml, "a: 1\nempty:\n", "a document")) {
      yaml["b"].val("two");
      yaml["empty"]["x"].val(1);
      yaml["empty"][0] = "y"; // an index under a mapping: nothing is made
      yaml["a"]["x"].val(1);  // under a value: nothing is made
      std::string sText = textOf(yaml);
      check(sText == "a: 1\nempty:\n  x: 1\nb: two\n", "the elements made in a document read from a file:\n" + sText);
    }
  }

  return testResult();
}
