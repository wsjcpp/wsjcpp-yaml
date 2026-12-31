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

// A document is a mapping (the usual case), an array, or a scalar; the markers '---' and
// '...' may stand around it; an empty file is an empty mapping; the byte order mark before
// a file is skipped

#include <iostream>
#include <sea5kg_yaml.h>
#include <string>

#include "helpers.h"

int main() {
  // a mapping inside the markers
  {
    sea5kg::yaml yaml;
    std::string sError;
    bool bLoaded = yaml.load_from_string("markers.yml", "---\na: 1\n...\n", sError);
    check(
      bLoaded && yaml.get_root()->is_map() && yaml.get_root()->has_element("a") &&
        yaml.get_root()->get_element("a")->get_value() == "1",
      "a mapping between '---' and '...'" + std::string(bLoaded ? "" : ": " + sError)
    );
  }
  // the second document of a file is not read
  {
    sea5kg::yaml yaml;
    std::string sError;
    bool bLoaded = yaml.load_from_string("two.yml", "a: 1\n---\nb: 2\n", sError);
    check(
      !bLoaded && sError.find("line 2") != std::string::npos && sError.find("second document") != std::string::npos,
      "a second document: an error with the line (got: " + sError + ")"
    );
  }
  // the root is an array
  {
    sea5kg::yaml yaml;
    std::string sError;
    bool bLoaded = yaml.load_from_string("array.yml", "- a\n- b\n", sError);
    check(
      bLoaded && yaml.get_root()->is_array() && yaml.get_root()->get_length() == 2 &&
        yaml.get_root()->get_element(0)->get_value() == "a" && yaml.get_root()->get_element(1)->get_value() == "b",
      "the root of the document is an array" + std::string(bLoaded ? "" : ": " + sError)
    );
    std::string sWritten;
    bool bSaved = bLoaded && yaml.save_to_string(sWritten, sError);
    check(bSaved && sWritten == "- a\n- b\n", "an array as the root, written back:\n" + sWritten);
  }
  // the root is a scalar
  {
    sea5kg::yaml yaml;
    std::string sError;
    bool bLoaded = yaml.load_from_string("scalar.yml", "just text\n  more\n", sError);
    check(
      bLoaded && yaml.get_root()->is_value() && yaml.get_root()->get_value() == "just text more",
      "the root of the document is a scalar, over two lines" + std::string(bLoaded ? "" : ": " + sError)
    );
  }
  {
    sea5kg::yaml yaml;
    std::string sError;
    bool bLoaded = yaml.load_from_string("scalar.yml", "--- just text\n", sError);
    check(
      bLoaded && yaml.get_root()->is_value() && yaml.get_root()->get_value() == "just text",
      "'--- scalar': the root is the scalar after the marker" + std::string(bLoaded ? "" : ": " + sError)
    );
  }
  {
    sea5kg::yaml yaml;
    std::string sError;
    bool bLoaded = yaml.load_from_string("quoted.yml", "\"quoted root\"\n", sError);
    check(
      bLoaded && yaml.get_root()->is_value() && yaml.get_root()->get_value() == "quoted root",
      "a quoted scalar as the root" + std::string(bLoaded ? "" : ": " + sError)
    );
  }
  // a mapping indented in the file
  {
    sea5kg::yaml yaml;
    std::string sError;
    bool bLoaded = yaml.load_from_string("indented.yml", "  a: 1\n  b: 2\n", sError);
    std::string sWritten;
    bool bSaved = bLoaded && yaml.save_to_string(sWritten, sError);
    check(
      bSaved && yaml.get_root()->get_element("a")->get_value() == "1" &&
        yaml.get_root()->get_element("b")->get_value() == "2" && sWritten == "  a: 1\n  b: 2\n",
      "a mapping indented by two spaces is read, and written back with its indentation" +
        std::string(bLoaded ? "" : ": " + sError)
    );
  }
  // nothing in the file
  {
    sea5kg::yaml yaml;
    std::string sError;
    bool bLoaded = yaml.load_from_string("empty.yml", "", sError);
    check(
      bLoaded && yaml.get_root()->is_map() && yaml.get_root()->get_keys().empty(), "an empty file is an empty mapping"
    );
    bLoaded = yaml.load_from_string("empty.yml", "\n\n  \n", sError);
    check(
      bLoaded && yaml.get_root()->is_map() && yaml.get_root()->get_keys().empty(),
      "a file of empty lines is an empty mapping"
    );
    bLoaded = yaml.load_from_string("comments.yml", "# one\n# two\n", sError);
    std::string sWritten;
    bool bSaved = bLoaded && yaml.save_to_string(sWritten, sError);
    check(
      bSaved && yaml.get_root()->is_map() && yaml.get_root()->get_keys().empty() && sWritten == "# one\n# two\n",
      "a file of comments only: an empty mapping, written back as it was"
    );
  }
  // the byte order mark
  {
    sea5kg::yaml yaml;
    std::string sError;
    bool bLoaded = yaml.load_from_string(
      "bom.yml",
      "\xEF\xBB\xBF"
      "a: 1\n",
      sError
    );
    check(bLoaded && yaml.get_root()->has_element("a"), "the byte order mark before a document is skipped");
  }
  // the file of fixed with the markers and the comments (doc.yml): it came from the corpus
  // when the markers began to be written back
  {
    sea5kg::yaml yaml;
    std::string sError;
    bool bLoaded = yaml.load_from_file(find_test_data_file("data/fixed/handmade/doc.yml"), sError);
    check(bLoaded, "doc.yml: " + sError);
    if (bLoaded) {
      checkValue(yaml, "bo_version", "v0.2.2");
      check(
        yaml.get_root()->get_element("bo_version")->get_comment() == "a trailing comment",
        "doc.yml: the trailing comment"
      );
      check(
        yaml.get_root()->get_element("empty")->is_undefined(),
        "doc.yml: nothing after the colon is a value that is not there"
      );
      checkValue(yaml, "nullval", "null");
      checkValue(yaml, "tilde", "~");
      check(
        yaml.get_root()->get_element("list")->is_array() && yaml.get_root()->get_element("list")->get_length() == 2,
        "doc.yml: the list"
      );
      check(
        yaml.get_root()->get_element("flow") != NULL && yaml.get_root()->get_element("flow")->is_array() &&
          yaml.get_root()->get_element("flow")->get_length() == 2 &&
          yaml.get_root()->get_element("flow")->get_element(0)->get_value() == "a",
        "doc.yml: a collection in one line is an array"
      );
      check(
        yaml.get_root()->get_element("mapflow") != NULL && yaml.get_root()->get_element("mapflow")->is_map() &&
          yaml.get_root()->get_element("mapflow")->get_element("x") != NULL &&
          yaml.get_root()->get_element("mapflow")->get_element("x")->get_value() == "1",
        "doc.yml: a mapping in one line is a mapping"
      );
    }
  }
  return testResult();
}
