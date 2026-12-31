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

#include <iostream>
#include <sstream>
#include <string>
#include <sea5kg_yaml.h>

std::string test_line_parser_WSJCPP_INT_TO_STR(int number) {
#if defined(__CODEGEARC__) && !defined(_WIN64)
  // TODO
  char buffer[] = {0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
                   0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0};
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
      bool is_array_item,
      std::string sName,
      sea5kg::yaml_quotes nNameQuotes,
      std::string sValue,
      sea5kg::yaml_quotes nValueQuotes,
      std::string sComment
    )
        : nNumberOfTest(nNumberOfTest), sLine(sLine), sPrefix(sPrefix), is_array_item(is_array_item), sName(sName),
          nNameQuotes(nNameQuotes), sValue(sValue), nValueQuotes(nValueQuotes), sComment(sComment) {
            //
          };
    int nNumberOfTest;
    std::string sLine;
    std::string sPrefix;
    bool is_array_item;
    std::string sName;
    sea5kg::yaml_quotes nNameQuotes;
    std::string sValue;
    sea5kg::yaml_quotes nValueQuotes;
    std::string sComment;
  };

  std::vector<LineTest> vTestLines;

  vTestLines.push_back(LineTest(
    1,
    "# Some comment 1 ",
    "",
    false, // array node
    "",
    sea5kg::WSJCPP_YAML_QUOTES_NONE, // name
    "",
    sea5kg::WSJCPP_YAML_QUOTES_NONE, // value
    "Some comment 1"                 // comment
  ));
  vTestLines.push_back(LineTest(
    2,
    "  test2: \"t\\\"wo\" # some comment 2  ",
    "  ",
    false, // array node
    "test2",
    sea5kg::WSJCPP_YAML_QUOTES_NONE, // name
    "t\"wo",
    sea5kg::WSJCPP_YAML_QUOTES_DOUBLE, // value
    "some comment 2"                   // comment
  ));
  vTestLines.push_back(LineTest(
    3,
    "  test3:",
    "  ",
    false, // array node
    "test3",
    sea5kg::WSJCPP_YAML_QUOTES_NONE, // name
    "",
    sea5kg::WSJCPP_YAML_QUOTES_NONE, // value
    ""                               // comment
  ));
  vTestLines.push_back(LineTest(
    4,
    "  - test4",
    "  ",
    true, // array node
    "",
    sea5kg::WSJCPP_YAML_QUOTES_NONE, // name
    "test4",
    sea5kg::WSJCPP_YAML_QUOTES_NONE, // value
    ""                               // comment
  ));
  vTestLines.push_back(LineTest(
    5,
    "",
    "",
    false, // array node
    "",
    sea5kg::WSJCPP_YAML_QUOTES_NONE, // name
    "",
    sea5kg::WSJCPP_YAML_QUOTES_NONE, // value
    ""                               // comment
  ));
  vTestLines.push_back(LineTest(
    6,
    "  - \"test4:111\"",
    "  ",
    true, // array node
    "",
    sea5kg::WSJCPP_YAML_QUOTES_NONE, // name
    "test4:111",
    sea5kg::WSJCPP_YAML_QUOTES_DOUBLE, // value
    ""                                 // comment
  ));
  vTestLines.push_back(LineTest(
    7,
    "issues: https://github.com/sea5kg/sea5kg-yaml/issues",
    "",
    false, // array node
    "issues",
    sea5kg::WSJCPP_YAML_QUOTES_NONE, // name
    "https://github.com/sea5kg/sea5kg-yaml/issues",
    sea5kg::WSJCPP_YAML_QUOTES_NONE, // value
    ""                               // comment
  ));

  int ret = 0;

  for (int i = 0; i < vTestLines.size(); i++) {
    LineTest test = vTestLines[i];
    std::string tagline = "{line:" + test_line_parser_WSJCPP_INT_TO_STR(test.nNumberOfTest) + ": '" + test.sLine + "'}";

    sea5kg::wsjcpp_yaml_parseble_line line(test.nNumberOfTest);
    std::string sError;
    // compare(tagline + ", parse_line",
    if (!line.parse_line(test.sLine, sError)) {
      std::cerr << tagline << ", parse_line: " << sError << std::endl;
      ret = -1;
      continue;
    }

    if (line.get_prefix() != test.sPrefix) {
      std::cerr << tagline << ", prefix expected '" << test.sPrefix << "', but got '" << line.get_prefix() << "'"
                << std::endl;
      ret = -1;
    }

    if (line.is_array_item() != test.is_array_item) {
      std::cerr << tagline << ", arrayitem expected" << std::endl;
      ret = -1;
    }

    if (line.get_name() != test.sName) {
      std::cerr << tagline << ", name expected '" << test.sName << "', but got '" << line.get_name() << "'" << std::endl;
      ret = -1;
    }

    if (line.get_value() != test.sValue) {
      std::cerr << tagline << ", value expected '" << test.sValue << "', but got '" << line.get_value() << "'"
                << std::endl;
      ret = -1;
    }

    if (line.get_comment() != test.sComment) {
      std::cerr << tagline << ", comment expected '" << test.sComment << "', but got '" << line.get_comment() << "'"
                << std::endl;
      ret = -1;
    }

    if (line.get_name_quotes() != test.nNameQuotes) {
      std::cerr << tagline << ", name-has-quotes expected" << std::endl;
      ret = -1;
    }

    if (line.get_value_quotes() != test.nValueQuotes) {
      std::cerr << tagline << ", value-quotes expected" << std::endl;
      ret = -1;
    }
  }
  return ret;
}