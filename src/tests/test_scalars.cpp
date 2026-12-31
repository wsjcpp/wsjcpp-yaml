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

// The scalars: what is read from the quotes and what is written to them
// - the escapes of a double quoted scalar the way the YAML specification says; an unknown
//   escape is an error
// - a single quoted scalar: '' is a quote, a backslash is a character like any other
// - a quote inside a plain value is a character of it; a text after a quoted string is an error
// - '#' starts a comment at the beginning of a line or after a space, not inside a value
// - the byte order mark before a file is not a part of the first name
// - what is written: the same escapes, a quote written twice in a single quoted string, and
//   the style of the quotes a value had is kept

#include <iostream>
#include <string>
#include <sea5kg_yaml.h>

#include "helpers.h"

// what the library reads for the value of 'a' in the line
static bool readValue(const std::string &sLine, std::string &sValue, std::string &sError, std::string *pComment) {
  sea5kg::yaml yaml;
  if (!yaml.load_from_string("scalars.yml", sLine + "\n", sError)) {
    return false;
  }
  if (!yaml.get_root()->has_element("a") || !yaml.get_root()->get_element("a")->is_value()) {
    sError = "there is no value 'a'";
    return false;
  }
  sValue = yaml.get_root()->get_element("a")->get_value();
  if (pComment != NULL) {
    *pComment = yaml.get_root()->get_element("a")->get_comment();
  }
  return true;
}

static void mustRead(const std::string &sScalar, const std::string &sExpected) {
  std::string sValue;
  std::string sError;
  if (!readValue("a: " + sScalar, sValue, sError, NULL)) {
    check(false, "read 'a: " + sScalar + "': " + sError);
    return;
  }
  check(
    sValue == sExpected, "read 'a: " + sScalar + "': got '" + shown(sValue) + "', expected '" + shown(sExpected) + "'"
  );
}

static void mustRefuse(const std::string &sLine) {
  std::string sValue;
  std::string sError;
  bool bLoaded = readValue(sLine, sValue, sError, NULL);
  check(
    !bLoaded && !sError.empty(),
    "'" + sLine + "' must be refused" +
      (bLoaded ? ", but it was read as '" + shown(sValue) + "'" : (sError.empty() ? ", but there is no error" : ""))
  );
}

// The value written in the quotes and read back must be the value again
static void mustWriteBack(sea5kg::yaml_quotes nQuotes, const std::string &sValue) {
  sea5kg::yaml yaml;
  yaml.get_root()->set_element_value("a", sValue, sea5kg::SEA5KG_YAML_QUOTES_NONE, nQuotes);
  std::string sWritten;
  std::string sError;
  if (!yaml.save_to_string(sWritten, sError)) {
    check(false, "write '" + shown(sValue) + "': " + sError);
    return;
  }
  sea5kg::yaml again;
  if (!again.load_from_string("written.yml", sWritten, sError)) {
    check(false, "written '" + shown(sValue) + "' can not be read back: " + sError);
    return;
  }
  if (!again.get_root()->has_element("a")) {
    check(false, "written '" + shown(sValue) + "': there is no 'a' in it:\n" + sWritten);
    return;
  }
  std::string sBack = again.get_root()->get_element("a")->get_value();
  check(sBack == sValue, "written '" + shown(sValue) + "' is read back as '" + shown(sBack) + "'");
}

int main() {
  // the escapes of a double quoted scalar
  mustRead("\"simple\"", "simple");
  mustRead("\"a \\\"quoted\\\" value, a back\\\\slash\"", "a \"quoted\" value, a back\\slash");
  mustRead("\"tab\\there\"", "tab\there");
  mustRead("\"line1\\nline2\"", "line1\nline2");
  mustRead("\"carriage\\rreturn\"", "carriage\rreturn");
  mustRead("\"\\0\\a\\b\\v\\f\\e\"", std::string("\0\a\b\v\f\x1B", 6));
  mustRead("\"\\x41\\x7F\"", std::string("A\x7F", 2));
  mustRead("\"\\xD0\\xBF\"", "\xC3\x90\xC2\xBF");     // \\xNN is a code point of one byte, not a byte of utf-8
  mustRead("\"\\u043F\\u0440\"", "\xD0\xBF\xD1\x80"); // two letters of another alphabet
  mustRead("\"\\U0001F600\"", "\xF0\x9F\x98\x80");    // a code point above 0xFFFF
  mustRead("\"\\uD83D\\uDE00\"", "\xF0\x9F\x98\x80"); // ... written as a pair of surrogates
  mustRead("\"\\N\\_\\L\\P\"", "\xC2\x85\xC2\xA0\xE2\x80\xA8\xE2\x80\xA9");
  mustRead("\"\\/\"", "/");
  mustRead("\"\\ \"", " ");         // a backslash and a space is a space
  mustRead("\"\\\ttab\"", "\ttab"); // a real tab after the backslash is a tab too
  mustRead("\"\"", "");

  // what is not a double quoted scalar
  mustRefuse("a: \"\\q\"");
  mustRefuse("a: \"\\u12\"");
  mustRefuse("a: \"\\U00110000\"");
  mustRefuse("a: \"unterminated");
  mustRefuse("a: \"two\" \"strings\"");

  // a single quoted scalar
  mustRead("'it''s'", "it's");
  mustRead("'it''''s a ''quoted'' value'", "it''s a 'quoted' value");
  mustRead("'C:\\dir\\file.txt'", "C:\\dir\\file.txt");
  mustRead("''", "");
  mustRefuse("a: 'unterminated");

  // a quote inside a plain value is a character of it
  mustRead("echo \"hello world\"", "echo \"hello world\"");
  mustRead("it's", "it's");
  mustRead("it's a ''quoted'' value", "it's a ''quoted'' value");
  mustRead("C:\\Windows\\System32", "C:\\Windows\\System32");
  {
    sea5kg::yaml yaml;
    std::string sError;
    bool bLoaded = yaml.load_from_string("plain.yml", "list:\n  - echo \"hi\"\n  - it's*\n  - \"quoted\"\n", sError);
    bool bOk = bLoaded && yaml.get_root()->get_element("list")->get_length() == 3 &&
               yaml.get_root()->get_element("list")->get_element(0)->get_value() == "echo \"hi\"" &&
               yaml.get_root()->get_element("list")->get_element(1)->get_value() == "it's*" &&
               yaml.get_root()->get_element("list")->get_element(2)->get_value() == "quoted";
    check(
      bOk, "a plain value of a list with quotes inside it is read as it is" + std::string(bLoaded ? "" : ": " + sError)
    );
  }

  // a text after a quoted string is an error; a quoted name is fine
  mustRefuse("\"./te\"st10\": one");
  {
    sea5kg::yaml yaml;
    std::string sError;
    bool bLoaded = yaml.load_from_string("name.yml", "\"key name\": one\n'a''b': two\n", sError);
    bool bOk = bLoaded && yaml.get_root()->has_element("key name") &&
               yaml.get_root()->get_element("key name")->get_value() == "one" && yaml.get_root()->has_element("a'b") &&
               yaml.get_root()->get_element("a'b")->get_value() == "two";
    check(bOk, "a quoted name is read" + std::string(bLoaded ? "" : ": " + sError));
  }

  // '#' starts a comment at the beginning of a line or after a space
  mustRead("abc#def", "abc#def");
  mustRead("C:\\dir#1", "C:\\dir#1");
  mustRead("http://host:8080/path#frag", "http://host:8080/path#frag");
  {
    std::string sValue;
    std::string sComment;
    std::string sError;
    bool bRead = readValue("a: abc # the comment", sValue, sError, &sComment);
    check(bRead && sValue == "abc" && sComment == "the comment", "a comment after a plain value");
    bRead = readValue("a: \"quoted\" # the comment", sValue, sError, &sComment);
    check(bRead && sValue == "quoted" && sComment == "the comment", "a comment after a quoted value");
    bRead = readValue("a: 'single' # the comment", sValue, sError, &sComment);
    check(bRead && sValue == "single" && sComment == "the comment", "a comment after a single quoted value");
    bRead = readValue("a: \"a # not a comment\"", sValue, sError, &sComment);
    check(bRead && sValue == "a # not a comment" && sComment.empty(), "'#' inside quotes is not a comment");
  }

  // the byte order mark
  {
    sea5kg::yaml yaml;
    std::string sError;
    bool bLoaded = yaml.load_from_string(
      "bom.yml",
      "\xEF\xBB\xBF"
      "a: one\n",
      sError
    );
    bool bOk = bLoaded && yaml.get_root()->has_element("a") && yaml.get_root()->get_element("a")->get_value() == "one";
    check(
      bOk,
      "the byte order mark before a file is not a part of the first name" + std::string(bLoaded ? "" : ": " + sError)
    );
  }

  // what is written: in double quotes
  std::string vValues[] = {
    "simple",
    "",
    "a \"quoted\" value",
    "back\\slash",
    "tab\there",
    "line1\nline2",
    "carriage\rreturn",
    std::string("\0\a\b\v\f\x1B\x7F", 7),
    "\x01\x02",
    "\xD0\xBF\xD1\x80\xF0\x9F\x98\x80",         // not ascii
    "\xC2\x85\xC2\xA0\xE2\x80\xA8\xE2\x80\xA9", // the characters YAML counts as a line or a special space
    "# not a comment",
    "a: b",
    "- not a list",
  };
  for (unsigned int i = 0; i < sizeof(vValues) / sizeof(vValues[0]); i++) {
    mustWriteBack(sea5kg::SEA5KG_YAML_QUOTES_DOUBLE, vValues[i]);
  }
  // ... in single quotes (no escapes there, a quote is written twice)
  std::string vSingle[] = {"simple", "", "it's", "it''s", "C:\\dir", "a \"b\" value", "# not a comment"};
  for (unsigned int i = 0; i < sizeof(vSingle) / sizeof(vSingle[0]); i++) {
    mustWriteBack(sea5kg::SEA5KG_YAML_QUOTES_SINGLE, vSingle[i]);
  }
  {
    // the text itself: the escapes are in it, not the control characters; the quote is doubled
    sea5kg::yaml yaml;
    yaml.get_root()->set_element_value(
      "d", "tab\there\n\"q\"", sea5kg::SEA5KG_YAML_QUOTES_NONE, sea5kg::SEA5KG_YAML_QUOTES_DOUBLE
    );
    yaml.get_root()->set_element_value("s", "it's", sea5kg::SEA5KG_YAML_QUOTES_NONE, sea5kg::SEA5KG_YAML_QUOTES_SINGLE);
    std::string sWritten;
    std::string sError;
    bool bSaved = yaml.save_to_string(sWritten, sError);
    check(bSaved && sWritten == "d: \"tab\\there\\n\\\"q\\\"\"\ns: 'it''s'\n", "the text written:\n" + sWritten);
  }
  {
    // names with quotes
    sea5kg::yaml yaml;
    sea5kg::yaml_node *pNode1 = new sea5kg::yaml_node(
      yaml.get_root(), &yaml, sea5kg::yaml_place_in_file(), sea5kg::SEA5KG_YAML_NODE_VALUE
    );
    pNode1->set_name("a \"quoted\" name", sea5kg::SEA5KG_YAML_QUOTES_DOUBLE);
    pNode1->set_value("one");
    yaml.get_root()->set_element("a \"quoted\" name", pNode1);
    sea5kg::yaml_node *pNode2 = new sea5kg::yaml_node(
      yaml.get_root(), &yaml, sea5kg::yaml_place_in_file(), sea5kg::SEA5KG_YAML_NODE_VALUE
    );
    pNode2->set_name("it's", sea5kg::SEA5KG_YAML_QUOTES_SINGLE);
    pNode2->set_value("two");
    yaml.get_root()->set_element("it's", pNode2);
    std::string sWritten;
    std::string sError;
    bool bSaved = yaml.save_to_string(sWritten, sError);
    sea5kg::yaml again;
    bool bLoaded = bSaved && again.load_from_string("names.yml", sWritten, sError);
    bool bOk = bLoaded && again.get_root()->has_element("a \"quoted\" name") &&
               again.get_root()->get_element("a \"quoted\" name")->get_value() == "one" &&
               again.get_root()->has_element("it's") && again.get_root()->get_element("it's")->get_value() == "two";
    check(
      bOk, "names with quotes are written and read back" + std::string(bLoaded ? "" : ": " + sError + "\n" + sWritten)
    );
  }
  {
    // the style of the quotes a value had is kept
    sea5kg::yaml yaml;
    std::string sError;
    bool bLoaded = yaml.load_from_string("styles.yml", "a: 'x'\nb: \"y\"\nc: z\n", sError);
    std::string sWritten;
    bool bSaved = bLoaded && yaml.save_to_string(sWritten, sError);
    check(bSaved && sWritten == "a: 'x'\nb: \"y\"\nc: z\n", "the style of the quotes is kept:\n" + sWritten);
  }

  return testResult();
}
