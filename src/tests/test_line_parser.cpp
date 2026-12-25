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

#include <iostream>
#include <sstream>
#include <string>
#include <wsjcpp_yaml.h>

std::string test_line_parser_WSJCPP_INT_TO_STR(int number) {
    #if defined(__CODEGEARC__) && !defined(_WIN64)
    // TODO
    char buffer[] = {
        0x0,0x0,0x0,0x0, 0x0,0x0,0x0,0x0,
        0x0,0x0,0x0,0x0, 0x0,0x0,0x0,0x0,
        0x0,0x0,0x0,0x0, 0x0,0x0,0x0,0x0,
        0x0,0x0,0x0,0x0, 0x0,0x0,0x0,0x0
    };
    #if __CODEGEARC__ == 0x0770
    // 12.2
    _itoa(number, buffer, 10);
    #else
    itoa(number, buffer, 10);
    #endif
    return std::string(buffer);
    #else
    return std::to_string(number);
    #endif
}

int main() {
     struct LineTest {
        LineTest(
            int nNumberOfTest,
            std::string sLine,
            std::string sPrefix,
            bool isArrayItem,
            std::string sName,
            wsjcpp::WsjcppYamlQuotes nNameQuotes,
            std::string sValue,
            wsjcpp::WsjcppYamlQuotes nValueQuotes,
            std::string sComment
        ) : nNumberOfTest(nNumberOfTest),
            sLine(sLine),
            sPrefix(sPrefix),
            isArrayItem(isArrayItem),
            sName(sName),
            nNameQuotes(nNameQuotes),
            sValue(sValue),
            nValueQuotes(nValueQuotes),
            sComment(sComment)
        {
            //
        };
        int nNumberOfTest;
        std::string sLine;
        std::string sPrefix;
        bool isArrayItem;
        std::string sName;
        wsjcpp::WsjcppYamlQuotes nNameQuotes;
        std::string sValue;
        wsjcpp::WsjcppYamlQuotes nValueQuotes;
        std::string sComment;
    };

    std::vector<LineTest> vTestLines;

    vTestLines.push_back(LineTest(1,
        "# Some comment 1 ", "",
        false, // array node
        "", wsjcpp::WSJCPP_YAML_QUOTES_NONE, // name
        "", wsjcpp::WSJCPP_YAML_QUOTES_NONE, // value
        "Some comment 1" // comment
    ));
    vTestLines.push_back(LineTest(2,
        "  test2: \"t\\\"wo\" # some comment 2  ", "  ",
        false,  // array node
        "test2", wsjcpp::WSJCPP_YAML_QUOTES_NONE, // name
        "t\"wo", wsjcpp::WSJCPP_YAML_QUOTES_DOUBLE, // value
        "some comment 2" // comment
    ));
    vTestLines.push_back(LineTest(3, 
        "  test3:", "  ",
        false, // array node
        "test3", wsjcpp::WSJCPP_YAML_QUOTES_NONE, // name
        "", wsjcpp::WSJCPP_YAML_QUOTES_NONE, // value
        "" // comment
    ));
    vTestLines.push_back(LineTest(4,
        "  - test4", "  ",
        true,  // array node
        "", wsjcpp::WSJCPP_YAML_QUOTES_NONE, // name
        "test4", wsjcpp::WSJCPP_YAML_QUOTES_NONE, // value
        "" // comment
    ));
    vTestLines.push_back(LineTest(5,
        "", "",
        false, // array node
        "", wsjcpp::WSJCPP_YAML_QUOTES_NONE, // name
        "", wsjcpp::WSJCPP_YAML_QUOTES_NONE, // value
        "" // comment
    ));
    vTestLines.push_back(LineTest(6,
        "  - \"test4:111\"", "  ",
        true, // array node
        "", wsjcpp::WSJCPP_YAML_QUOTES_NONE, // name
        "test4:111", wsjcpp::WSJCPP_YAML_QUOTES_DOUBLE, // value
        "" // comment
    ));
    vTestLines.push_back(LineTest(7,
        "issues: https://github.com/wsjcpp/wsjcpp-yaml/issues", "",
        false, // array node
        "issues", wsjcpp::WSJCPP_YAML_QUOTES_NONE,  // name
        "https://github.com/wsjcpp/wsjcpp-yaml/issues", wsjcpp::WSJCPP_YAML_QUOTES_NONE, // value
        "" // comment
    ));

    int ret = 0;

    for (int i = 0; i < vTestLines.size(); i++) {
        LineTest test = vTestLines[i];
        std::string tagline = "{line:" + test_line_parser_WSJCPP_INT_TO_STR(test.nNumberOfTest) + ": '" + test.sLine + "'}";

        wsjcpp::WsjcppYamlParsebleLine line(test.nNumberOfTest);
        std::string sError;
            // compare(tagline + ", parseLine",
        if (!line.parseLine(test.sLine, sError)) {
            std::cerr << tagline << ", parseLine: " << sError << std::endl;
            ret = -1;
            continue;
        }

        if (line.getPrefix() != test.sPrefix) {
            std::cerr << tagline << ", prefix expected '" << test.sPrefix << "', but got '" << line.getPrefix() << "'" << std::endl;
            ret = -1;
        }

        if (line.isArrayItem() != test.isArrayItem) {
            std::cerr << tagline << ", arrayitem expected" << std::endl;
            ret = -1;
        }

        if (line.getName() != test.sName) {
            std::cerr << tagline << ", name expected '" << test.sName << "', but got '" << line.getName() << "'" << std::endl;
            ret = -1;
        }

        if (line.getValue() != test.sValue) {
            std::cerr << tagline << ", value expected '" << test.sValue << "', but got '" << line.getValue() << "'" << std::endl;
            ret = -1;
        }

        if (line.getComment() != test.sComment) {
            std::cerr << tagline << ", comment expected '" << test.sComment << "', but got '" << line.getComment() << "'" << std::endl;
            ret = -1;
        }

        if (line.getNameQuotes() != test.nNameQuotes) {
            std::cerr << tagline << ", name-has-quotes expected" << std::endl;
            ret = -1;
        }

        if (line.getValueQuotes() != test.nValueQuotes) {
            std::cerr << tagline << ", value-quotes expected" << std::endl;
            ret = -1;
        }
    }
    return ret;
}