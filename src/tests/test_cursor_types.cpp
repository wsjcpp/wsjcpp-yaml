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

// What the text of a value is (issue #46): is_int, is_float, is_bool, is_string of the cursor.
// A quoted text is a string, whatever it looks like; a plain one is what it looks like, and a
// string when it is none of the others; null is none of them. The getters take what they say

#include <iostream>
#include <string>
#include <sea5kg_yaml.h>

#include "helpers.h"

struct Case {
  const char *sName;
  const char *sText;
  bool bInt;
  bool bFloat;
  bool bBool;
  bool bString;
};

static const Case CASES[] = {
  {"i", "123", true, false, false, false},
  {"n", "-5", true, false, false, false},
  {"big", "9223372036854775807", true, false, false, false},
  {"f", "1.5", false, true, false, false},
  {"g", ".5", false, true, false, false},
  {"h", "1e3", false, true, false, false},
  {"w", "2.0", false, true, false, false},
  {"neg", "-0.25", false, true, false, false},
  {"b1", "yes", false, false, true, false},
  {"b2", "True", false, false, true, false},
  {"b3", "on", false, false, true, false},
  {"b4", "OFF", false, false, true, false},
  {"b5", "false", false, false, true, false},
  {"s", "abc", false, false, false, true},
  {"t", "true story", false, false, false, true},
  {"x", "12:30", false, false, false, true},
  {"path", "/usr/bin", false, false, false, true},
  {"ver", "v0.2.2", false, false, false, true},
  {"q", "\"123\"", false, false, false, true},
  {"qn", "\"1.5\"", false, false, false, true},
  {"qb", "\"yes\"", false, false, false, true},
  {"qs", "'it''s'", false, false, false, true},
  {"nothing", "", false, false, false, false},
  {"nl", "null", false, false, false, false},
  {"nt", "~", false, false, false, false},
  {"toobig", "9223372036854775808", false, false, false, true},
  {"plus", "+7", true, false, false, false},
  {"words", "1 2", false, false, false, true},
  {"dots", "1.2.3", false, false, false, true},
};

// does the call of a getter throw
static bool throws(const sea5kg::yaml_cursor &cursor, int nGetter) {
  try {
    switch (nGetter) {
    case 0:
      (void)cursor.val_int();
      break;
    case 1:
      (void)cursor.val_float();
      break;
    case 2:
      (void)cursor.val_bool();
      break;
    default:
      (void)cursor.val_double();
      break;
    }
  } catch (const std::exception &) {
    return true;
  }
  return false;
}

int main() {
  int nCases = sizeof(CASES) / sizeof(CASES[0]);
  // the document of the cases
  std::string sDocument;
  for (int i = 0; i < nCases; i++) {
    sDocument += std::string(CASES[i].sName) + ":" + (CASES[i].sText[0] == '\0' ? "" : " ") + CASES[i].sText + "\n";
  }
  sea5kg::yaml yaml;
  if (!loadYaml(yaml, sDocument, "the values of every kind")) {
    return testResult();
  }
  for (int i = 0; i < nCases; i++) {
    const Case &c = CASES[i];
    sea5kg::yaml_cursor cursor = yaml[c.sName];
    bool bOk = cursor.is_int() == c.bInt && cursor.is_float() == c.bFloat && cursor.is_bool() == c.bBool &&
               cursor.is_string() == c.bString;
    if (c.bInt || c.bFloat || c.bBool || c.bString) {
      bOk = bOk && cursor.is_value();
    }
    std::string sWhat = std::string("'") + c.sName + "' (" + shown(c.sText) + "): is_int " +
                        (cursor.is_int() ? "yes" : "no") + ", is_float " + (cursor.is_float() ? "yes" : "no") +
                        ", is_bool " + (cursor.is_bool() ? "yes" : "no") + ", is_string " +
                        (cursor.is_string() ? "yes" : "no") + "; expected " +
                        (c.bInt      ? "an int"
                         : c.bFloat  ? "a float"
                         : c.bBool   ? "a bool"
                         : c.bString ? "a string"
                                     : "null");
    check(bOk, sWhat);
    // the getters take what is_int, is_float, is_bool say — and throw on the rest
    // the getters take what is_int, is_float, is_bool say - and throw on the rest (an integer
    // that does not fit in an int is checked below)
    bool bIntFits = c.bInt && std::string(c.sName) != "big";
    check(throws(cursor, 0) == !bIntFits, sWhat + ": val_int " + (bIntFits ? "gives it" : "throws"));
    check(throws(cursor, 1) == !c.bFloat, sWhat + ": val_float " + (c.bFloat ? "gives it" : "throws"));
    check(throws(cursor, 3) == !c.bFloat, sWhat + ": val_double " + (c.bFloat ? "gives it" : "throws"));
    check(throws(cursor, 2) == !c.bBool, sWhat + ": val_bool " + (c.bBool ? "gives it" : "throws"));
  }
  // one of them, or null
  for (int i = 0; i < nCases; i++) {
    const Case &c = CASES[i];
    int nOf = (c.bInt ? 1 : 0) + (c.bFloat ? 1 : 0) + (c.bBool ? 1 : 0) + (c.bString ? 1 : 0);
    check(nOf <= 1, std::string("the case '") + c.sName + "' is of one kind in the table");
  }
  // the values the getters give
  check(yaml["i"].val_int() == 123 && yaml["n"].val_int() == -5 && yaml["plus"].val_int() == 7, "val_int");
  bool bThrew = false;
  try {
    (void)yaml["big"].val_int(); // an integer that does not fit in an int
  } catch (const std::exception &e) {
    bThrew = std::string(e.what()).find("fit in an int") != std::string::npos;
  }
  check(bThrew, "val_int of an integer too big for an int throws, and says so");
  check(
    yaml["f"].val_float() == 1.5f && yaml["g"].val_float() == 0.5f && yaml["h"].val_double() == 1000.0,
    "val_float, val_double"
  );
  check(yaml["b1"].val_bool() && yaml["b2"].val_bool() && yaml["b3"].val_bool(), "yes, True, on are true");
  check(!yaml["b4"].val_bool() && !yaml["b5"].val_bool(), "OFF, false are false");

  // on a cursor of nothing, of a mapping, of an array, of a value that is not there: none of them
  {
    sea5kg::yaml_cursor nothing = yaml["nope"];
    check(
      !nothing.is_int() && !nothing.is_float() && !nothing.is_bool() && !nothing.is_string() && nothing.val_int() == 0 &&
        nothing.val_float() == 0.0f && !nothing.val_bool(),
      "a cursor of an element that is not there: none of them, and 0"
    );
    sea5kg::yaml other;
    if (loadYaml(other, "m:\n  a: 1\narr:\n  - 1\nu:\n", "not values")) {
      check(
        !other["m"].is_int() && !other["m"].is_string() && !other["arr"].is_int() && !other["arr"].is_string(),
        "a mapping and an array are not values"
      );
      check(!other["u"].is_int() && !other["u"].is_string(), "nothing after the colon is not a value");
    }
  }

  // what is set through the cursor is what it is; a float that is a whole number is written
  // '2.0', not '2.' — a number for a reader of YAML
  {
    sea5kg::yaml made;
    made["s"].val(std::string("1234"));
    made["i"].val(7);
    made["b"].val(true);
    made["f"].val(1.5f);
    made["whole"].val(2.0f);
    made["whole2"].val(3.0);
    check(made["s"].is_string() && !made["s"].is_int(), "a string set through the cursor is a string");
    check(
      made["i"].is_int() && made["b"].is_bool() && made["f"].is_float(),
      "a number, a boolean, a float set through the cursor"
    );
    std::string sText;
    std::string sError;
    bool bSaved = made.save_to_string(sText, sError);
    check(
      bSaved && sText == "s: \"1234\"\ni: 7\nb: yes\nf: 1.5\nwhole: 2.0\nwhole2: 3.0\n",
      "a float that is a whole number is written with its point:\n" + sText
    );
    sea5kg::yaml again;
    if (loadYaml(again, sText, "the document made by the cursor")) {
      check(
        again["whole"].is_float() && again["whole"].val_float() == 2.0f && !again["whole"].is_int(), "read back: a float"
      );
      check(again["whole2"].val_double() == 3.0, "read back: a double");
      check(again["s"].is_string() && again["i"].is_int() && again["b"].is_bool(), "read back: the kinds are kept");
    }
  }

  return testResult();
}
