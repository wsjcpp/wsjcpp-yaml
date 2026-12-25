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

// A problem of a file is an error with the number of its line: the parser does not throw,
// and it prints nothing. The errors of a file: a key that is there already, a tab in the
// indentation, a quoted scalar that is not closed, a text after a quoted scalar, a wrong
// indentation, '? key' without ': value', ': value' without '? key', what is not supported yet

#include <iostream>
#include <sstream>
#include <string>
#include <wsjcpp_yaml.h>

#include "helpers.h"

// The document must be refused: false from loadFromString, no exception, the error says the
// line, and nothing is printed to stdout/stderr
static void mustBeRefused(const std::string &sText, int nLine, const std::string &sWhat, const std::string &sWordsOfError) {
    std::ostringstream coutCaptured;
    std::ostringstream cerrCaptured;
    std::streambuf *pOldOut = std::cout.rdbuf(coutCaptured.rdbuf());
    std::streambuf *pOldErr = std::cerr.rdbuf(cerrCaptured.rdbuf());
    std::string sError = "<no error>";
    bool bLoaded = true;
    bool bThrew = false;
    try {
        wsjcpp::WsjcppYaml yaml;
        bLoaded = yaml.loadFromString("errors.yml", sText, sError);
    } catch (const std::exception &e) {
        bThrew = true;
        sError = std::string("an exception was thrown: ") + e.what();
    }
    std::cout.rdbuf(pOldOut);
    std::cerr.rdbuf(pOldErr);
    std::string sPrinted = coutCaptured.str() + cerrCaptured.str();
    std::string sPrefix = "errors.yml:line " + std::to_string(nLine) + ": "; // the name of the file, then the line
    check(!bThrew && !bLoaded && sError.find(sPrefix) == 0 && sError.find(sWordsOfError) != std::string::npos
        && sPrinted.empty(),
        sWhat + ": expected '" + sPrefix + "…" + sWordsOfError + "…', got '" + sError + "'"
        + (sPrinted.empty() ? "" : ", printed: " + sPrinted));
}

int main() {
    // a key that is there already
    mustBeRefused("a: 1\na: 2\n", 2, "a key twice", "the key 'a' is already there, on the line 1");
    mustBeRefused("map:\n  x: 1\n  x: 2\n", 3, "a key twice inside a mapping", "the key 'x' is already there, on the line 2");
    mustBeRefused("list:\n- a: 1\n  a: 2\n", 3, "a key twice inside an item of a list", "the key 'a' is already there, on the line 2");
    mustBeRefused("map:\n  a: 1\nother: 2\nmap: 3\n", 4, "a key of the root twice, with a mapping in it before", "the key 'map' is already there, on the line 1");
    mustBeRefused("\"key\": 1\nkey: 2\n", 2, "a quoted key and the same key plain", "the key 'key' is already there, on the line 1");

    // the indentation
    mustBeRefused("a:\n\tb: 1\n", 2, "a tab in the indentation", "a tab may not be used for indentation");
    mustBeRefused("a: 1\n  b: 2\n", 2, "a mapping that is indented deeper for no reason", "a wrong indentation");
    mustBeRefused("map:\n  a: 1\n c: 2\n", 3, "an indentation that does not match", "a wrong indentation");
    mustBeRefused("list:\n  - a: 1\n b: 2\n", 3, "an indentation that does not match, in a list", "a wrong indentation");
    mustBeRefused("map:\n  - a\n   - b\n", 3, "the items of an array on different columns", "a wrong indentation");

    // the quotes
    mustBeRefused("a: \"unterminated\n", 1, "a double quoted scalar that is not closed", "is not closed");
    mustBeRefused("a: 'unterminated\n", 1, "a single quoted scalar that is not closed", "is not closed");
    mustBeRefused("a: \"two\" texts\n", 1, "a text after a quoted scalar", "a text stands after a quoted scalar");
    mustBeRefused("a: \"\\q\"\n", 1, "an escape that does not exist", "unknown escape sequence");
    mustBeRefused("\"./te\"st10\": one\n", 1, "a quote inside a quoted key", "a text stands after a quoted scalar");

    // the explicit keys
    mustBeRefused("? key\nnext: 1\n", 1, "'? key' without ': value' after it", "expected ': value' on the next line after '? key'");
    mustBeRefused(": value\n", 1, "': value' without '? key' before it", "without '? key' before it");
    mustBeRefused("a: 1\n: value\n", 2, "': value' in the middle of a mapping", "without '? key' before it");

    // what is not a line of a mapping
    mustBeRefused("a: 1\njust text\n", 2, "a scalar among the lines of a mapping", "expected 'key: value'");

    // what is not supported yet
    mustBeRefused("a: |\n  text\n", 1, "a block scalar", "a block scalar (| or >) is not supported yet");
    mustBeRefused("a: >\n  text\n", 1, "a folded block scalar", "a block scalar (| or >) is not supported yet");
    mustBeRefused("a: |-\n  text\n", 1, "a block scalar with a chomping indicator", "a block scalar (| or >) is not supported yet");

    // the name of the file is a part of the error
    {
        wsjcpp::WsjcppYaml yaml;
        std::string sError = "<no error>";
        bool bLoaded = yaml.loadFromFile(find_test_data_file("data/corpus/handmade/tabs.yml"), sError);
        check(!bLoaded && sError.find("tabs.yml:line 2: a tab may not be used for indentation") != std::string::npos,
            "an error of a file names the file and the line (got: " + sError + ")");
    }

    // after an error a new document can be read with the same object
    {
        wsjcpp::WsjcppYaml yaml;
        std::string sError;
        bool bRefused = !yaml.loadFromString("bad.yml", "a: \"unterminated\n", sError);
        bool bLoaded = yaml.loadFromString("good.yml", "a: 1\n", sError);
        check(bRefused && bLoaded && yaml.getRoot()->getElement("a")->getValue() == "1", "a good document after a bad one");
    }

    return testResult();
}
