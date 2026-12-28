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
LIABILITY, WHETHER IN AN ACTION, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

Official Source Code: https://github.com/wsjcpp/wsjcpp-yaml
*/

// What the library writes for a text made by code: a value or a name that would be read back
// as something else - a number, null, a boolean - or that can not stand in a YAML file as it
// is, is written in double quotes, so that it is read back as this text. What was read from a
// file is written the way it was written there; a number or a boolean set as what it is is
// written as it is. And the markers '---' and '...' of a document are written back

#include <iostream>
#include <string>
#include <vector>
#include <wsjcpp_yaml.h>

#include "helpers.h"

// the document 'a: <the value>' made by code, as the library writes it
static std::string writtenValue(const std::string &sValue) {
  wsjcpp::WsjcppYaml yaml;
  yaml.getRoot()->setElementValue("a", sValue);
  std::string sWritten;
  std::string sError;
  if (!yaml.saveToString(sWritten, sError)) {
    check(false, "could not write the value '" + shown(sValue) + "': " + sError);
    return "<not written>";
  }
  return sWritten;
}

// the document '<the name>: x' made by code, as the library writes it
static std::string writtenName(const std::string &sName) {
  wsjcpp::WsjcppYaml yaml;
  yaml.getRoot()->setElementValue(sName, "x");
  std::string sWritten;
  std::string sError;
  if (!yaml.saveToString(sWritten, sError)) {
    check(false, "could not write the name '" + shown(sName) + "': " + sError);
    return "<not written>";
  }
  return sWritten;
}

// every text of the list is a value that the library writes in double quotes, as it is (the
// texts hold nothing that is escaped inside the quotes)
static void checkQuoted(const std::vector<std::string> &vValues, const std::string &sWhat) {
  for (size_t i = 0; i < vValues.size(); i++) {
    std::string sWritten = writtenValue(vValues[i]);
    check(
      sWritten == "a: \"" + vValues[i] + "\"\n",
      sWhat + ": '" + shown(vValues[i]) + "' is written as " + shown(sWritten)
    );
  }
}

// every text of the list is a value that the library writes as it is, without quotes
static void checkPlain(const std::vector<std::string> &vValues, const std::string &sWhat) {
  for (size_t i = 0; i < vValues.size(); i++) {
    std::string sWritten = writtenValue(vValues[i]);
    check(
      sWritten == "a: " + vValues[i] + "\n", sWhat + ": '" + shown(vValues[i]) + "' is written as " + shown(sWritten)
    );
  }
}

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

// the texts a program may hold: each one set by code must be read back as the same text
static std::vector<std::string> trickyTexts() {
  std::vector<std::string> vRet;
  const char *aTexts[] = {
    "",
    "1234",
    "0",
    "12.5",
    "-1",
    "+7",
    ".5",
    "0x1F",
    "1e5",
    "1_000",
    "12:30",
    "1.2.3",
    "2026-12-28",
    "null",
    "Null",
    "TRUE",
    "~",
    "yes",
    "Off",
    "y",
    "N",
    "-x",
    "? x",
    ": x",
    "[a]",
    "{a: 1}",
    "*ref",
    "!tag",
    "|x",
    ">x",
    "'x",
    "\"x",
    "%x",
    "@x",
    "`x",
    "#x",
    "\\x",
    "a: b",
    "a:",
    "x #y",
    " x",
    "x ",
    "a\tb",
    "a\nb",
    "a\x01"
    "b",
    "\x7F",
    "abc",
    "a:b",
    "v0.2.2",
    "/usr/bin",
    "École",
    "Привет",
    "a\"b",
    "a\\b"
  };
  for (unsigned int i = 0; i < sizeof(aTexts) / sizeof(aTexts[0]); i++) {
    vRet.push_back(aTexts[i]);
  }
  return vRet;
}

int main() {
  // a value that looks like a number is a string: in quotes (in YAML 1.1 '12:30' is a number
  // too, and a date is a date)
  checkQuoted(
    {"1234", "0", "12.5", "-1", "+7", ".5", "0x1F", "1e5", "1_000", "12:30", "1.2.3", "127.0.0.1", "2026-12-28"},
    "a value that looks like a number"
  );
  // a value that looks like null or like a boolean
  checkQuoted(
    {"null", "Null", "NULL", "~", "true", "False", "TRUE", "yes", "No", "on", "Off", "y", "N"},
    "a value that looks like null or like a boolean"
  );
  check(
    writtenValue("") == "a: \"\"\n",
    "an empty value is written as \"\", not as null (got " + shown(writtenValue("")) + ")"
  );

  // a sign of YAML in front
  checkQuoted(
    {"-x",
     "? x",
     ": x",
     ",x",
     "[a]",
     "]x",
     "{a: 1}",
     "}x",
     "&anchor",
     "*ref",
     "!tag",
     "|x",
     ">x",
     "'x",
     "%x",
     "@x",
     "`x",
     "#x"},
    "a value that starts with a sign of YAML"
  );
  // what can not stand in a plain scalar: ': ' ends a key, ' #' starts a comment, the spaces of
  // the ends are lost
  checkQuoted({"a: b", "a:", "x #y", " x", "x "}, "a value that can not stand as it is");

  // a value that can stand as it is: written as it is
  checkPlain(
    {"abc", "true story", "no problem", "a:b", "x#y", "v0.2.2", "/usr/bin", "_x", "École", "Привет", "a\"b", "a\\b"},
    "a value that can stand as it is"
  );

  // a control character is escaped inside the quotes
  check(writtenValue("a\tb") == "a: \"a\\tb\"\n", "a tab in a value (got " + shown(writtenValue("a\tb")) + ")");
  check(writtenValue("a\nb") == "a: \"a\\nb\"\n", "a line break in a value (got " + shown(writtenValue("a\nb")) + ")");
  check(
    writtenValue(std::string("a\x01") + "b") == "a: \"a\\x01b\"\n",
    "a control character in a value (got " + shown(writtenValue(std::string("a\x01") + "b")) + ")"
  );
  // a quote and a backslash are escaped too
  check(writtenValue("\"x") == "a: \"\\\"x\"\n", "a quote in a value (got " + shown(writtenValue("\"x")) + ")");
  check(writtenValue("\\x") == "a: \"\\\\x\"\n", "a backslash in a value (got " + shown(writtenValue("\\x")) + ")");
  // the quotes asked for are kept
  {
    wsjcpp::WsjcppYaml yaml;
    yaml.getRoot()->setElementValue("a", "1234", wsjcpp::WSJCPP_YAML_QUOTES_NONE, wsjcpp::WSJCPP_YAML_QUOTES_SINGLE);
    std::string sWritten;
    std::string sError;
    bool bSaved = yaml.saveToString(sWritten, sError);
    check(bSaved && sWritten == "a: '1234'\n", "a value with single quotes asked for (got " + shown(sWritten) + ")");
  }

  // a name made by code
  check(
    writtenName("1234") == "\"1234\": x\n", "a name that looks like a number (got " + shown(writtenName("1234")) + ")"
  );
  check(writtenName("") == "\"\": x\n", "an empty name (got " + shown(writtenName("")) + ")");
  check(writtenName("a: b") == "\"a: b\": x\n", "a name with ': ' (got " + shown(writtenName("a: b")) + ")");
  check(writtenName("null") == "\"null\": x\n", "a name that looks like null (got " + shown(writtenName("null")) + ")");
  check(writtenName("abc") == "abc: x\n", "a name that can stand as it is (got " + shown(writtenName("abc")) + ")");

  // what was read from a file is written the way it was written there
  {
    wsjcpp::WsjcppYaml yaml;
    std::string sDocument = "a: 1234\nb: \"1234\"\nc: 'it''s'\nd: null\ne: yes\nf: ~\ng: -1\n";
    if (loadYaml(yaml, sDocument, "the way of writing")) {
      std::string sWritten;
      std::string sError;
      bool bSaved = yaml.saveToString(sWritten, sError);
      check(bSaved && sWritten == sDocument, "a file is written back the way it was written:\n" + sWritten);
    }
  }

  // a value set by code on a node read from a file: a string is a string there too
  {
    wsjcpp::WsjcppYaml yaml;
    if (loadYaml(yaml, "port: 1234\nhost: localhost\n", "a config")) {
      yaml.getRoot()->getElement("port")->setValue("9999");
      yaml.getRoot()->getElement("host")->setValue("");
      yaml.getRoot()->setElementValue("new", "true");
      std::string sWritten;
      std::string sError;
      bool bSaved = yaml.saveToString(sWritten, sError);
      check(
        bSaved && sWritten == "port: \"9999\"\nhost: \"\"\nnew: \"true\"\n",
        "a value changed by code in a document read from a file:\n" + sWritten
      );
    }
  }

  // a number or a boolean set as what it is: written as it is; a string is a string
  {
    wsjcpp::WsjcppYaml yaml;
    yaml.getRoot()->setElementValue("port", "0");
    yaml.getRoot()->setElementValue("ratio", "0");
    yaml.getRoot()->setElementValue("enabled", "x");
    yaml.getRoot()->setElementValue("name", "x");
    yaml["port"].val(9999);
    yaml["ratio"].val(1.5);
    yaml["enabled"].val(true);
    yaml["name"].val("1234");
    std::string sWritten;
    std::string sError;
    bool bSaved = yaml.saveToString(sWritten, sError);
    check(
      bSaved && sWritten == "port: 9999\nratio: 1.5\nenabled: yes\nname: \"1234\"\n",
      "a number and a boolean set as what they are, and a string:\n" + sWritten
    );
  }

  // a document made by code: a config with maps and arrays in it, the indent is made by the
  // library, two spaces deeper at every level
  {
    wsjcpp::WsjcppYaml yaml;
    wsjcpp::WsjcppYamlNode *pRoot = yaml.getRoot();
    pRoot->setElementValue("app_version", "v0.2.2");
    pRoot->createElementMap("server");
    wsjcpp::WsjcppYamlNode *pServer = pRoot->getElement("server");
    pServer->setElementValue("host", "localhost");
    pServer->setElementValue("port", "9999");
    pServer->createElementArray("dirs");
    wsjcpp::WsjcppYamlNode *pDirs = pServer->getElement("dirs");
    pDirs->appendElementValue("/var/lib/demo");
    pDirs->appendElementValue("/tmp");
    // a map made by hand, without a parent at first, and attached with setElement
    wsjcpp::yaml_place_in_file place;
    wsjcpp::WsjcppYamlNode *pUser = new wsjcpp::WsjcppYamlNode(NULL, &yaml, place, wsjcpp::WSJCPP_YAML_NODE_MAP);
    pUser->setElementValue("login", "1234");
    pUser->setElementValue("password", "a b #c");
    pServer->setElement("user", pUser);
    pRoot->setElementValue("startup", "yes");
    std::string sExpected = ""
                            "app_version: v0.2.2\n"
                            "server:\n"
                            "  host: localhost\n"
                            "  port: \"9999\"\n"
                            "  dirs:\n"
                            "    - /var/lib/demo\n"
                            "    - /tmp\n"
                            "  user:\n"
                            "    login: \"1234\"\n"
                            "    password: \"a b #c\"\n"
                            "startup: \"yes\"\n";
    check(textOf(yaml) == sExpected, "a config made by code:\n" + textOf(yaml));
  }

  // what was set by code is read back as the same text: the values and the names
  {
    std::vector<std::string> vTexts = trickyTexts();
    wsjcpp::WsjcppYaml yaml;
    for (size_t i = 0; i < vTexts.size(); i++) {
      yaml.getRoot()->setElementValue("k" + std::to_string(i), vTexts[i]);
    }
    std::string sWritten;
    std::string sError;
    if (yaml.saveToString(sWritten, sError)) {
      wsjcpp::WsjcppYaml again;
      if (loadYaml(again, sWritten, "the document made by code")) {
        for (size_t i = 0; i < vTexts.size(); i++) {
          checkValue(again, ("k" + std::to_string(i)).c_str(), vTexts[i]);
        }
      }
    } else {
      check(false, "could not write the values made by code: " + sError);
    }
    wsjcpp::WsjcppYaml yaml2;
    for (size_t i = 0; i < vTexts.size(); i++) {
      yaml2.getRoot()->setElementValue(vTexts[i], "v");
    }
    std::string sWritten2;
    if (yaml2.saveToString(sWritten2, sError)) {
      wsjcpp::WsjcppYaml again;
      if (loadYaml(again, sWritten2, "the document with the names made by code")) {
        for (size_t i = 0; i < vTexts.size(); i++) {
          wsjcpp::WsjcppYamlNode *pNode = again.getRoot()->getElement(vTexts[i]);
          check(
            pNode != NULL && pNode->isValue() && pNode->getValue() == "v",
            "the name '" + shown(vTexts[i]) + "' is read back as it was set"
          );
        }
      }
    } else {
      check(false, "could not write the names made by code: " + sError);
    }
  }

  // the spaces between the text and the '#' of a comment are written back as they were; a
  // comment set by code gets the usual one space
  {
    wsjcpp::WsjcppYaml yaml;
    std::string sDocument = "a: 1   # three\nb:    # four\n  c: 2\nd: \"x\"  # two\n";
    if (loadYaml(yaml, sDocument, "the spaces before a comment")) {
      std::string sWritten = textOf(yaml);
      check(sWritten == sDocument, "the spaces before a comment are kept:\n" + sWritten);
      yaml.getRoot()->getElement("a")->setComment("new");
      std::string sWrittenNew = textOf(yaml);
      check(
        sWrittenNew.find("a: 1   # new\n") != std::string::npos,
        "a comment set by code keeps the spacing of the line:\n" + sWrittenNew
      );
    }
    // a comment made by code: one space
    wsjcpp::WsjcppYaml made;
    made.getRoot()->setElementValue("a", "1");
    made.getRoot()->getElement("a")->setComment("made by code");
    check(textOf(made) == "a: \"1\" # made by code\n", "a comment made by code:\n" + textOf(made));
  }

  // the markers of the document are written back
  {
    struct Case {
      const char *sDocument;
      const char *sWritten;
    };
    Case aCases[] = {
      {"---\na: 1\n...\n", "---\na: 1\n...\n"},
      {"a: 1\n", "a: 1\n"},
      {"--- a: 1\n", "---\na: 1\n"},
      {"--- a: 1\n    b: 2\n", "---\na: 1\nb: 2\n"},
      {"--- - a\n    - b\n", "---\n- a\n- b\n"},
      {"a: 1\n...\n", "a: 1\n...\n"},
      {"---\n- a\n- b\n...\n", "---\n- a\n- b\n...\n"},
      {"--- just text\n...\n", "---\njust text\n...\n"},
    };
    for (unsigned int i = 0; i < sizeof(aCases) / sizeof(aCases[0]); i++) {
      wsjcpp::WsjcppYaml yaml;
      if (loadYaml(yaml, aCases[i].sDocument, "a document with markers")) {
        std::string sWritten;
        std::string sError;
        bool bSaved = yaml.saveToString(sWritten, sError);
        check(
          bSaved && sWritten == aCases[i].sWritten,
          std::string("the document '") + shown(aCases[i].sDocument) + "' is written back as '" +
            shown(aCases[i].sWritten) + "' (got '" + shown(sWritten) + "')"
        );
      }
    }
    // a line of such a document that is less indented than its start is an error
    {
      wsjcpp::WsjcppYaml yaml;
      std::string sError;
      bool bLoaded = yaml.loadFromString("less.yml", "--- a: 1\n  b: 2\n", sError);
      check(
        !bLoaded && sError.find("line 2") != std::string::npos && sError.find("less indented") != std::string::npos,
        "a line less indented than the start of the document: an error (got: " + sError + ")"
      );
    }
    // a document made by code has no markers, and clear() forgets them
    wsjcpp::WsjcppYaml yaml;
    yaml.getRoot()->setElementValue("a", "b");
    check(textOf(yaml) == "a: b\n", "a document made by code has no markers:\n" + textOf(yaml));
    loadYaml(yaml, "---\na: 1\n...\n", "a document with markers");
    yaml.clear();
    check(textOf(yaml) == "\n", "after clear() the document is empty, without markers:\n" + textOf(yaml));
  }

  return testResult();
}
