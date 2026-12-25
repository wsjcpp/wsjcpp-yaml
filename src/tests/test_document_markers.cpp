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

// A document is a mapping (the usual case), an array, or a scalar; the markers '---' and
// '...' may stand around it; an empty file is an empty mapping; the byte order mark before
// a file is skipped

#include <iostream>
#include <string>
#include <wsjcpp_yaml.h>

#include "helpers.h"

int main() {
    // a mapping inside the markers
    {
        wsjcpp::WsjcppYaml yaml;
        std::string sError;
        bool bLoaded = yaml.loadFromString("markers.yml", "---\na: 1\n...\n", sError);
        check(bLoaded && yaml.getRoot()->isMap() && yaml.getRoot()->hasElement("a")
            && yaml.getRoot()->getElement("a")->getValue() == "1",
            "a mapping between '---' and '...'" + std::string(bLoaded ? "" : ": " + sError));
    }
    // the second document of a file is not read
    {
        wsjcpp::WsjcppYaml yaml;
        std::string sError;
        bool bLoaded = yaml.loadFromString("two.yml", "a: 1\n---\nb: 2\n", sError);
        check(!bLoaded && sError.find("line 2") != std::string::npos && sError.find("second document") != std::string::npos,
            "a second document: an error with the line (got: " + sError + ")");
    }
    // the root is an array
    {
        wsjcpp::WsjcppYaml yaml;
        std::string sError;
        bool bLoaded = yaml.loadFromString("array.yml", "- a\n- b\n", sError);
        check(bLoaded && yaml.getRoot()->isArray() && yaml.getRoot()->getLength() == 2
            && yaml.getRoot()->getElement(0)->getValue() == "a" && yaml.getRoot()->getElement(1)->getValue() == "b",
            "the root of the document is an array" + std::string(bLoaded ? "" : ": " + sError));
        std::string sWritten;
        bool bSaved = bLoaded && yaml.saveToString(sWritten, sError);
        check(bSaved && sWritten == "- a\n- b\n", "an array as the root, written back:\n" + sWritten);
    }
    // the root is a scalar
    {
        wsjcpp::WsjcppYaml yaml;
        std::string sError;
        bool bLoaded = yaml.loadFromString("scalar.yml", "just text\n  more\n", sError);
        check(bLoaded && yaml.getRoot()->isValue() && yaml.getRoot()->getValue() == "just text more",
            "the root of the document is a scalar, over two lines" + std::string(bLoaded ? "" : ": " + sError));
    }
    {
        wsjcpp::WsjcppYaml yaml;
        std::string sError;
        bool bLoaded = yaml.loadFromString("scalar.yml", "--- just text\n", sError);
        check(bLoaded && yaml.getRoot()->isValue() && yaml.getRoot()->getValue() == "just text",
            "'--- scalar': the root is the scalar after the marker" + std::string(bLoaded ? "" : ": " + sError));
    }
    {
        wsjcpp::WsjcppYaml yaml;
        std::string sError;
        bool bLoaded = yaml.loadFromString("quoted.yml", "\"quoted root\"\n", sError);
        check(bLoaded && yaml.getRoot()->isValue() && yaml.getRoot()->getValue() == "quoted root",
            "a quoted scalar as the root" + std::string(bLoaded ? "" : ": " + sError));
    }
    // a mapping indented in the file
    {
        wsjcpp::WsjcppYaml yaml;
        std::string sError;
        bool bLoaded = yaml.loadFromString("indented.yml", "  a: 1\n  b: 2\n", sError);
        std::string sWritten;
        bool bSaved = bLoaded && yaml.saveToString(sWritten, sError);
        check(bSaved && yaml.getRoot()->getElement("a")->getValue() == "1" && yaml.getRoot()->getElement("b")->getValue() == "2"
            && sWritten == "  a: 1\n  b: 2\n",
            "a mapping indented by two spaces is read, and written back with its indentation" + std::string(bLoaded ? "" : ": " + sError));
    }
    // nothing in the file
    {
        wsjcpp::WsjcppYaml yaml;
        std::string sError;
        bool bLoaded = yaml.loadFromString("empty.yml", "", sError);
        check(bLoaded && yaml.getRoot()->isMap() && yaml.getRoot()->getKeys().empty(), "an empty file is an empty mapping");
        bLoaded = yaml.loadFromString("empty.yml", "\n\n  \n", sError);
        check(bLoaded && yaml.getRoot()->isMap() && yaml.getRoot()->getKeys().empty(), "a file of empty lines is an empty mapping");
        bLoaded = yaml.loadFromString("comments.yml", "# one\n# two\n", sError);
        std::string sWritten;
        bool bSaved = bLoaded && yaml.saveToString(sWritten, sError);
        check(bSaved && yaml.getRoot()->isMap() && yaml.getRoot()->getKeys().empty() && sWritten == "# one\n# two\n",
            "a file of comments only: an empty mapping, written back as it was");
    }
    // the byte order mark
    {
        wsjcpp::WsjcppYaml yaml;
        std::string sError;
        bool bLoaded = yaml.loadFromString("bom.yml", "\xEF\xBB\xBF" "a: 1\n", sError);
        check(bLoaded && yaml.getRoot()->hasElement("a"), "the byte order mark before a document is skipped");
    }
    // the file of the corpus with the markers and the comments (doc.yml)
    {
        wsjcpp::WsjcppYaml yaml;
        std::string sError;
        bool bLoaded = yaml.loadFromFile(find_test_data_file("data/corpus/handmade/doc.yml"), sError);
        check(bLoaded, "doc.yml: " + sError);
        if (bLoaded) {
            checkValue(yaml, "bo_version", "v0.2.2");
            check(yaml.getRoot()->getElement("bo_version")->getComment() == "a trailing comment", "doc.yml: the trailing comment");
            check(yaml.getRoot()->getElement("empty")->isUndefined(), "doc.yml: nothing after the colon is a value that is not there");
            checkValue(yaml, "nullval", "null");
            checkValue(yaml, "tilde", "~");
            check(yaml.getRoot()->getElement("list")->isArray() && yaml.getRoot()->getElement("list")->getLength() == 2, "doc.yml: the list");
            checkValue(yaml, "flow", "[a, b]");
            checkValue(yaml, "mapflow", "{x: 1}");
        }
    }
    return testResult();
}
