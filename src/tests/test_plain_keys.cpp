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

// A key is any text up to the colon that is followed by a space or ends the line: a path,
// with dots, slashes and backslashes in it; a text with spaces; a quoted text (also when the
// colon stands right after the quote, without a space). A colon inside a value (not followed
// by a space) is a character of the value — a path of windows, an address, a time

#include <iostream>
#include <string>
#include <wsjcpp_yaml.h>

#include "helpers.h"

int main() {
    wsjcpp::WsjcppYaml yaml;
    loadYaml(yaml,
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
        "the keys of a config.yml");
    checkValue(yaml, "bo_version", "v0.2.2");
    checkValue(yaml, "key with space", "1");
    checkValue(yaml, "key", "two");
    checkValue(yaml, "\xD0\xBA\xD0\xBB\xD1\x8E\xD1\x87", "\xD0\xB7\xD0\xBD\xD0\xB0\xD1\x87\xD0\xB5\xD0\xBD\xD0\xB8\xD0\xB5");
    checkValue(yaml, "a quoted key", "ok");
    checkValue(yaml, "./te", "11");
    checkValue(yaml, "./tf", "11");
    checkValue(yaml, "key.with-many.chars_and/slashes", "x");
    checkValue(yaml, "a#b", "c#d");
    check(yaml.getRoot()->getKeys().size() == 10, "the number of the keys of the root (got " + std::to_string(yaml.getRoot()->getKeys().size()) + ")");

    wsjcpp::WsjcppYamlNode *pWorkdirs = yaml.getRoot()->getElement("workdirs");
    check(pWorkdirs->isMap() && pWorkdirs->getKeys().size() == 2, "workdirs: a mapping with the two directories");
    check(pWorkdirs->hasElement("/home/user/develop/bo") && pWorkdirs->hasElement("C:\\Users\\sea\\proj"),
        "workdirs: the keys are the paths, as they are written");
    wsjcpp::WsjcppYamlNode *pBase = pWorkdirs->getElement("/home/user/develop/bo")->getElement("servers")->getElement("base");
    checkValue(yaml, "bo_version", "v0.2.2");
    check(pBase->getElement("host")->getValue() == "127.0.0.1", "host");
    check(pBase->getElement("port")->getValue() == "4319", "port");
    check(pBase->getElement("url")->getValue() == "http://host:8080/path", "a value with colons in it: an address");
    check(pBase->getElement("time")->getValue() == "12:30", "a value with a colon in it: a time");
    check(pBase->getElement("path_win")->getValue() == "C:\\Users\\sea\\proj", "a value with a colon in it: a path of windows");
    wsjcpp::WsjcppYamlNode *pWin = pWorkdirs->getElement("C:\\Users\\sea\\proj")->getElement("ignore");
    check(pWin->isValue() && pWin->getValue() == "[]", "[]: an empty collection is kept as it is written");

    // the quotes a key was written with are kept
    std::string sWritten;
    std::string sError;
    bool bSaved = yaml.saveToString(sWritten, sError);
    check(bSaved && sWritten.find("\"./te\": 11\n\"./tf\": 11\n") != std::string::npos,
        "written back: the quotes of the keys are kept, and the space before the colon is not:\n" + sWritten);

    // a colon that is not followed by a space makes the whole line a scalar: the document is one
    wsjcpp::WsjcppYaml scalar;
    loadYaml(scalar, "a:1\n", "a document of one scalar");
    check(scalar.getRoot()->isValue() && scalar.getRoot()->getValue() == "a:1", "'a:1' is a scalar, not a key");

    // the values of a list with colons in them
    wsjcpp::WsjcppYaml list;
    loadYaml(list, "list:\n  - C:\\Windows\\System32\n  - http://h:80/p\n  - 12:30\n", "a list of scalars with colons");
    wsjcpp::WsjcppYamlNode *pList = list.getRoot()->getElement("list");
    check(pList->isArray() && pList->getLength() == 3 && pList->getElement(0)->getValue() == "C:\\Windows\\System32"
        && pList->getElement(1)->getValue() == "http://h:80/p" && pList->getElement(2)->getValue() == "12:30",
        "the items of the list are scalars, not mappings");

    return testResult();
}
