/*
MIT License

Copyright (c) 2019-2025 wsjcpp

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
#include <wsjcpp_yaml.h>

static int g_nFailed = 0;

static void check(bool bCondition, const std::string &sWhat) {
    if (bCondition) {
        return;
    }
    std::cerr << "FAILED: " << sWhat << std::endl;
    g_nFailed++;
}

// the string for a message: the control characters as \n \r \t \xNN
static std::string shown(const std::string &sValue) {
    std::string sRet;
    for (size_t i = 0; i < sValue.length(); i++) {
        unsigned char c = static_cast<unsigned char>(sValue[i]);
        if (c == '\n') {
            sRet += "\\n";
        } else if (c == '\r') {
            sRet += "\\r";
        } else if (c == '\t') {
            sRet += "\\t";
        } else if (c < 0x20 || c == 0x7F) {
            char sBuffer[8];
            snprintf(sBuffer, sizeof(sBuffer), "\\x%02X", c);
            sRet += sBuffer;
        } else {
            sRet += sValue[i];
        }
    }
    return sRet;
}

// what the library reads for the value of 'a' in the line
static bool readValue(const std::string &sLine, std::string &sValue, std::string &sError, std::string *pComment) {
    WsjcppYaml yaml;
    if (!yaml.loadFromString("scalars.yml", sLine + "\n", sError)) {
        return false;
    }
    if (!yaml.getRoot()->hasElement("a") || !yaml.getRoot()->getElement("a")->isValue()) {
        sError = "there is no value 'a'";
        return false;
    }
    sValue = yaml.getRoot()->getElement("a")->getValue();
    if (pComment != NULL) {
        *pComment = yaml.getRoot()->getElement("a")->getComment();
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
    check(sValue == sExpected, "read 'a: " + sScalar + "': got '" + shown(sValue) + "', expected '" + shown(sExpected) + "'");
}

static void mustRefuse(const std::string &sLine) {
    std::string sValue;
    std::string sError;
    bool bLoaded = readValue(sLine, sValue, sError, NULL);
    check(!bLoaded && !sError.empty(), "'" + sLine + "' must be refused" +
        (bLoaded ? ", but it was read as '" + shown(sValue) + "'" : (sError.empty() ? ", but there is no error" : "")));
}

// The value written in the quotes and read back must be the value again
static void mustWriteBack(WsjcppYamlQuotes nQuotes, const std::string &sValue) {
    WsjcppYaml yaml;
    yaml.getRoot()->setElementValue("a", sValue, WSJCPP_YAML_QUOTES_NONE, nQuotes);
    std::string sWritten;
    std::string sError;
    if (!yaml.saveToString(sWritten, sError)) {
        check(false, "write '" + shown(sValue) + "': " + sError);
        return;
    }
    WsjcppYaml again;
    if (!again.loadFromString("written.yml", sWritten, sError)) {
        check(false, "written '" + shown(sValue) + "' can not be read back: " + sError);
        return;
    }
    if (!again.getRoot()->hasElement("a")) {
        check(false, "written '" + shown(sValue) + "': there is no 'a' in it:\n" + sWritten);
        return;
    }
    std::string sBack = again.getRoot()->getElement("a")->getValue();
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
    mustRead("\"\\xD0\\xBF\"", "\xC3\x90\xC2\xBF"); // \\xNN is a code point of one byte, not a byte of utf-8
    mustRead("\"\\u043F\\u0440\"", "\xD0\xBF\xD1\x80"); // two letters of another alphabet
    mustRead("\"\\U0001F600\"", "\xF0\x9F\x98\x80"); // a code point above 0xFFFF
    mustRead("\"\\uD83D\\uDE00\"", "\xF0\x9F\x98\x80"); // ... written as a pair of surrogates
    mustRead("\"\\N\\_\\L\\P\"", "\xC2\x85\xC2\xA0\xE2\x80\xA8\xE2\x80\xA9");
    mustRead("\"\\/\"", "/");
    mustRead("\"\\ \"", " "); // a backslash and a space is a space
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
        WsjcppYaml yaml;
        std::string sError;
        bool bLoaded = yaml.loadFromString("plain.yml", "list:\n  - echo \"hi\"\n  - it's*\n  - \"quoted\"\n", sError);
        bool bOk = bLoaded && yaml.getRoot()->getElement("list")->getLength() == 3
            && yaml.getRoot()->getElement("list")->getElement(0)->getValue() == "echo \"hi\""
            && yaml.getRoot()->getElement("list")->getElement(1)->getValue() == "it's*"
            && yaml.getRoot()->getElement("list")->getElement(2)->getValue() == "quoted";
        check(bOk, "a plain value of a list with quotes inside it is read as it is" + std::string(bLoaded ? "" : ": " + sError));
    }

    // a text after a quoted string is an error; a quoted name is fine
    mustRefuse("\"./te\"st10\": one");
    {
        WsjcppYaml yaml;
        std::string sError;
        bool bLoaded = yaml.loadFromString("name.yml", "\"key name\": one\n'a''b': two\n", sError);
        bool bOk = bLoaded && yaml.getRoot()->hasElement("key name") && yaml.getRoot()->getElement("key name")->getValue() == "one"
            && yaml.getRoot()->hasElement("a'b") && yaml.getRoot()->getElement("a'b")->getValue() == "two";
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
        WsjcppYaml yaml;
        std::string sError;
        bool bLoaded = yaml.loadFromString("bom.yml", "\xEF\xBB\xBF" "a: one\n", sError);
        bool bOk = bLoaded && yaml.getRoot()->hasElement("a") && yaml.getRoot()->getElement("a")->getValue() == "one";
        check(bOk, "the byte order mark before a file is not a part of the first name" + std::string(bLoaded ? "" : ": " + sError));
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
        "\xD0\xBF\xD1\x80\xF0\x9F\x98\x80", // not ascii
        "\xC2\x85\xC2\xA0\xE2\x80\xA8\xE2\x80\xA9", // the characters YAML counts as a line or a special space
        "# not a comment",
        "a: b",
        "- not a list",
    };
    for (unsigned int i = 0; i < sizeof(vValues) / sizeof(vValues[0]); i++) {
        mustWriteBack(WSJCPP_YAML_QUOTES_DOUBLE, vValues[i]);
    }
    // ... in single quotes (no escapes there, a quote is written twice)
    std::string vSingle[] = {"simple", "", "it's", "it''s", "C:\\dir", "a \"b\" value", "# not a comment"};
    for (unsigned int i = 0; i < sizeof(vSingle) / sizeof(vSingle[0]); i++) {
        mustWriteBack(WSJCPP_YAML_QUOTES_SINGLE, vSingle[i]);
    }
    {
        // the text itself: the escapes are in it, not the control characters; the quote is doubled
        WsjcppYaml yaml;
        yaml.getRoot()->setElementValue("d", "tab\there\n\"q\"", WSJCPP_YAML_QUOTES_NONE, WSJCPP_YAML_QUOTES_DOUBLE);
        yaml.getRoot()->setElementValue("s", "it's", WSJCPP_YAML_QUOTES_NONE, WSJCPP_YAML_QUOTES_SINGLE);
        std::string sWritten;
        std::string sError;
        bool bSaved = yaml.saveToString(sWritten, sError);
        check(bSaved && sWritten == "d: \"tab\\there\\n\\\"q\\\"\"\ns: 'it''s'\n", "the text written:\n" + sWritten);
    }
    {
        // names with quotes
        WsjcppYaml yaml;
        WsjcppYamlNode *pNode1 = new WsjcppYamlNode(yaml.getRoot(), &yaml, WsjcppYamlPlaceInFile(), WSJCPP_YAML_NODE_VALUE);
        pNode1->setName("a \"quoted\" name", WSJCPP_YAML_QUOTES_DOUBLE);
        pNode1->setValue("one");
        yaml.getRoot()->setElement("a \"quoted\" name", pNode1);
        WsjcppYamlNode *pNode2 = new WsjcppYamlNode(yaml.getRoot(), &yaml, WsjcppYamlPlaceInFile(), WSJCPP_YAML_NODE_VALUE);
        pNode2->setName("it's", WSJCPP_YAML_QUOTES_SINGLE);
        pNode2->setValue("two");
        yaml.getRoot()->setElement("it's", pNode2);
        std::string sWritten;
        std::string sError;
        bool bSaved = yaml.saveToString(sWritten, sError);
        WsjcppYaml again;
        bool bLoaded = bSaved && again.loadFromString("names.yml", sWritten, sError);
        bool bOk = bLoaded && again.getRoot()->hasElement("a \"quoted\" name") && again.getRoot()->getElement("a \"quoted\" name")->getValue() == "one"
            && again.getRoot()->hasElement("it's") && again.getRoot()->getElement("it's")->getValue() == "two";
        check(bOk, "names with quotes are written and read back" + std::string(bLoaded ? "" : ": " + sError + "\n" + sWritten));
    }
    {
        // the style of the quotes a value had is kept
        WsjcppYaml yaml;
        std::string sError;
        bool bLoaded = yaml.loadFromString("styles.yml", "a: 'x'\nb: \"y\"\nc: z\n", sError);
        std::string sWritten;
        bool bSaved = bLoaded && yaml.saveToString(sWritten, sError);
        check(bSaved && sWritten == "a: 'x'\nb: \"y\"\nc: z\n", "the style of the quotes is kept:\n" + sWritten);
    }

    if (g_nFailed == 0) {
        std::cout << "all checks passed" << std::endl;
    } else {
        std::cerr << g_nFailed << " check(s) failed" << std::endl;
    }
    return g_nFailed == 0 ? 0 : -1;
}
