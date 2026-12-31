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

// A key is any text up to the colon that is followed by a space or ends the line: a path,
// with dots, slashes and backslashes in it; a text with spaces; a quoted text (also when the
// colon stands right after the quote, without a space). A colon inside a value (not followed
// by a space) is a character of the value — a path of windows, an address, a time

#include <iostream>
#include <string>
#include <sea5kg_yaml.h>

#include "helpers.h"

int main() {
  sea5kg::yaml yaml;
  loadYaml(
    yaml,
    "bo_version: v0.2.2\n"
    "workdirs:\n"
    "  /home/user/develop/bo:\n"
    "    servers:\n"
    "      base:\n"
    "        host: 127.0.0.1\n"
    "        port: 4319\n"
    "        url: http://host:8080/path\n"
    "        time: 12:30\n"
    "        path_win: C:\\Users\\sea\\proj\n"
    "  C:\\Users\\sea\\proj:\n"
    "    ignore: []\n"
    "key with space: 1\n"
    "key : two\n"
    "\"\\u043A\\u043B\\u044E\\u0447\": \"\\u0437\\u043D\\u0430\\u0447\\u0435\\u043D\\u0438\\u0435\"\n"
    "'a quoted key': ok\n"
    "\"./te\" : 11\n"
    "\"./tf\":11\n"
    "key.with-many.chars_and/slashes: x\n"
    "#the comment\n"
    "a#b: c#d\n",
    "the keys of a config.yml"
  );
  checkValue(yaml, "bo_version", "v0.2.2");
  checkValue(yaml, "key with space", "1");
  checkValue(yaml, "key", "two");
  checkValue(
    yaml, "\xD0\xBA\xD0\xBB\xD1\x8E\xD1\x87", "\xD0\xB7\xD0\xBD\xD0\xB0\xD1\x87\xD0\xB5\xD0\xBD\xD0\xB8\xD0\xB5"
  );
  checkValue(yaml, "a quoted key", "ok");
  checkValue(yaml, "./te", "11");
  checkValue(yaml, "./tf", "11");
  checkValue(yaml, "key.with-many.chars_and/slashes", "x");
  checkValue(yaml, "a#b", "c#d");
  check(
    yaml.get_root()->get_keys().size() == 10,
    "the number of the keys of the root (got " + std::to_string(yaml.get_root()->get_keys().size()) + ")"
  );

  sea5kg::yaml_node *pWorkdirs = yaml.get_root()->get_element("workdirs");
  check(pWorkdirs->is_map() && pWorkdirs->get_keys().size() == 2, "workdirs: a mapping with the two directories");
  check(
    pWorkdirs->has_element("/home/user/develop/bo") && pWorkdirs->has_element("C:\\Users\\sea\\proj"),
    "workdirs: the keys are the paths, as they are written"
  );
  sea5kg::yaml_node *pBase =
    pWorkdirs->get_element("/home/user/develop/bo")->get_element("servers")->get_element("base");
  checkValue(yaml, "bo_version", "v0.2.2");
  check(pBase->get_element("host")->get_value() == "127.0.0.1", "host");
  check(pBase->get_element("port")->get_value() == "4319", "port");
  check(pBase->get_element("url")->get_value() == "http://host:8080/path", "a value with colons in it: an address");
  check(pBase->get_element("time")->get_value() == "12:30", "a value with a colon in it: a time");
  check(
    pBase->get_element("path_win")->get_value() == "C:\\Users\\sea\\proj", "a value with a colon in it: a path of windows"
  );
  sea5kg::yaml_node *pWin = pWorkdirs->get_element("C:\\Users\\sea\\proj")->get_element("ignore");
  check(pWin->is_array() && pWin->get_length() == 0, "[]: an empty array of a directory");

  // the quotes a key was written with are kept
  std::string sWritten;
  std::string sError;
  bool bSaved = yaml.save_to_string(sWritten, sError);
  check(
    bSaved && sWritten.find("\"./te\": 11\n\"./tf\": 11\n") != std::string::npos,
    "written back: the quotes of the keys are kept, and the space before the colon is not:\n" + sWritten
  );

  // a colon that is not followed by a space makes the whole line a scalar: the document is one
  sea5kg::yaml scalar;
  loadYaml(scalar, "a:1\n", "a document of one scalar");
  check(scalar.get_root()->is_value() && scalar.get_root()->get_value() == "a:1", "'a:1' is a scalar, not a key");

  // the values of a list with colons in them
  sea5kg::yaml list;
  loadYaml(list, "list:\n  - C:\\Windows\\System32\n  - http://h:80/p\n  - 12:30\n", "a list of scalars with colons");
  sea5kg::yaml_node *pList = list.get_root()->get_element("list");
  check(
    pList->is_array() && pList->get_length() == 3 && pList->get_element(0)->get_value() == "C:\\Windows\\System32" &&
      pList->get_element(1)->get_value() == "http://h:80/p" && pList->get_element(2)->get_value() == "12:30",
    "the items of the list are scalars, not mappings"
  );

  return testResult();
}
