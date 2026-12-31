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
LIABILITY, WHETHER IN AN ACTION, CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

Official Source Code: https://github.com/sea5kg/sea5kg-yaml
*/

// The layer of values: a document as plain values (sea5kg::yaml_value) — parse, to_string,
// quote. A program works with the values and does not see the nodes, the comments or the way
// the file was written; what is written is read back as the same values

#include <chrono>
#include <iostream>
#include <sea5kg_yaml.h>
#include <sstream>
#include <string>
#include <vector>

#include "helpers.h"

using sea5kg::yaml_value;

static const char *S_DOCUMENT = ""
                                "# a comment\n"
                                "name: demo\n"
                                "port: 9999\n"
                                "host: \"127.0.0.1\"\n"
                                "path: '/var/log'\n"
                                "nothing:\n"
                                "n1: null\n"
                                "n2: ~\n"
                                "flag: yes\n"
                                "empty_map: {}\n"
                                "empty_list: []\n"
                                "flow: [a, b]\n"
                                "list:\n"
                                "  - one\n"
                                "  - 2\n"
                                "  - \"3\"\n"
                                "  - key: v1\n"
                                "    n: 7\n"
                                "  - - a\n"
                                "    - b\n"
                                "server:\n"
                                "  host: localhost\n"
                                "  ports:\n"
                                "    - 1\n"
                                "    - 2\n"
                                "  nested:\n"
                                "    deep: x\n";

// a snapshot of a project, the way a client of bo sends it to the server: 18000 files
static std::string snapshot(int nFiles) {
  std::ostringstream sOut;
  for (int i = 0; i < nFiles; i++) {
    sOut << "\"src/dir" << (i % 97) << "/file_" << i << ".cpp\":\n"
         << "  \"last_modify\": " << (1700000000 + i) << "." << (i % 1000000000) << "\n"
         << "  \"last_modify_formatted\": \"2023-11-14 22:13:" << (i % 60 < 10 ? "0" : "") << (i % 60) << "\"\n"
         << "  \"md5\": \"" << std::hex << i << std::dec << "\"\n"
         << "  \"required_sync\": \"UPDATE\"\n"
         << "  \"size\": " << i << "\n"
         << "  \"version\": 1\n"
         << "  \"mode\": 420\n";
  }
  return sOut.str();
}

int main() {
  // a document is read into values
  {
    yaml_value root;
    std::string sError;
    bool bParsed = sea5kg::parse(S_DOCUMENT, root, sError);
    check(bParsed, "the document is read: " + sError);
    if (bParsed) {
      check(root.is_map() && root.map.size() == 13, "the root is a mapping of 13 elements");
      check(
        root.map.size() == 13 && root.map[0].first == "name" && root.map[12].first == "server",
        "the elements are in the order of the document"
      );
      long long nNumber = 0;
      // scalars: plain, quoted in double quotes, in single quotes
      const yaml_value *pName = root.find("name");
      check(
        pName != NULL && pName->is_scalar() && pName->scalar == "demo" && !pName->quoted, "'name' is a plain scalar"
      );
      const yaml_value *pPort = root.find("port");
      check(
        pPort != NULL && pPort->is_scalar() && !pPort->quoted && pPort->to_long_long(nNumber) && nNumber == 9999,
        "'port' is the number 9999"
      );
      const yaml_value *pHost = root.find("host");
      check(
        pHost != NULL && pHost->is_scalar() && pHost->quoted && pHost->scalar == "127.0.0.1" &&
          !pHost->to_long_long(nNumber),
        "a quoted number is a string"
      );
      const yaml_value *pPath = root.find("path");
      check(pPath != NULL && pPath->quoted && pPath->scalar == "/var/log", "single quotes: a string too");
      // nothing: no value, null, ~
      check(root.find("nothing") != NULL && root.find("nothing")->is_null(), "nothing after the colon is null");
      check(root.find("n1") != NULL && root.find("n1")->is_null(), "null is null");
      check(root.find("n2") != NULL && root.find("n2")->is_null(), "~ is null");
      check(
        root.find("flag") != NULL && !root.find("flag")->is_null() && root.find("flag")->scalar == "yes",
        "yes is a scalar"
      );
      check(root.find("name") != NULL && !root.find("name")->is_null(), "a text is not null");
      // empty collections, a collection written in one line
      check(
        root.find("empty_map") != NULL && root.find("empty_map")->is_map() && root.find("empty_map")->map.empty(),
        "{} is an empty mapping"
      );
      check(
        root.find("empty_list") != NULL && root.find("empty_list")->is_sequence() &&
          root.find("empty_list")->seq.empty(),
        "[] is an empty array"
      );
      check(
        root.find("flow") != NULL && root.find("flow")->is_sequence() && root.find("flow")->seq.size() == 2 &&
          root.find("flow")->seq[0].scalar == "a",
        "a collection in one line is an array"
      );
      // an array with everything in it
      const yaml_value *pList = root.find("list");
      check(pList != NULL && pList->is_sequence() && pList->seq.size() == 5, "'list' is an array of 5 items");
      if (pList != NULL && pList->seq.size() == 5) {
        check(
          pList->seq[0].scalar == "one" && pList->seq[1].to_long_long(nNumber) && nNumber == 2, "an item is a scalar"
        );
        check(pList->seq[2].quoted && pList->seq[2].scalar == "3", "a quoted item is a string");
        check(
          pList->seq[3].is_map() && pList->seq[3].map.size() == 2 && pList->seq[3].find("key") != NULL &&
            pList->seq[3].find("key")->scalar == "v1" && pList->seq[3].find("n") != NULL &&
            pList->seq[3].find("n")->to_long_long(nNumber) && nNumber == 7,
          "an item is a mapping"
        );
        check(
          pList->seq[4].is_sequence() && pList->seq[4].seq.size() == 2 && pList->seq[4].seq[0].scalar == "a" &&
            pList->seq[4].seq[1].scalar == "b",
          "an item is an array"
        );
      }
      // a mapping in a mapping
      const yaml_value *pServer = root.find("server");
      check(
        pServer != NULL && pServer->is_map() && pServer->find("host") != NULL &&
          pServer->find("host")->scalar == "localhost" && pServer->find("ports") != NULL &&
          pServer->find("ports")->is_sequence() && pServer->find("ports")->seq.size() == 2 &&
          pServer->find("nested") != NULL && pServer->find("nested")->find("deep") != NULL &&
          pServer->find("nested")->find("deep")->scalar == "x",
        "a mapping in a mapping, an array in a mapping"
      );
      // what is not there
      check(root.find("nope") == NULL, "find gives NULL when there is no such key");
      check(pName != NULL && pName->find("name") == NULL, "find on a scalar gives NULL");
      const yaml_value &cRoot = root;
      check(cRoot.find("name") != NULL && cRoot.find("name")->scalar == "demo", "find works on a constant value too");
    }
  }

  // the root of the document is an array, a scalar, an empty mapping, an empty array
  {
    yaml_value root;
    std::string sError;
    check(
      sea5kg::parse("- a\n- b\n", root, sError) && root.is_sequence() && root.seq.size() == 2 &&
        root.seq[1].scalar == "b",
      "the root is an array"
    );
    check(
      sea5kg::parse("just text\n", root, sError) && root.is_scalar() && root.scalar == "just text",
      "the root is a scalar"
    );
    check(sea5kg::parse("", root, sError) && root.is_map() && root.map.empty(), "an empty file is an empty mapping");
    check(sea5kg::parse("{}", root, sError) && root.is_map() && root.map.empty(), "{} is an empty mapping");
    check(sea5kg::parse("[]", root, sError) && root.is_sequence() && root.seq.empty(), "[] is an empty array");
    check(
      sea5kg::parse("---\na: 1\n...\n", root, sError) && root.is_map() && root.find("a") != NULL &&
        root.find("a")->scalar == "1",
      "the markers of the document are just read over"
    );
  }

  // what can not be read is an error with the line
  {
    yaml_value root;
    std::string sError;
    bool bOk = sea5kg::parse("a: 1\na: 2\n", root, sError);
    check(
      !bOk && sError.find("line 2") != std::string::npos,
      "a key that is there already is an error (got: " + sError + ")"
    );
    bOk = sea5kg::parse("a: 1\n\tb: 2\n", root, sError);
    check(
      !bOk && sError.find("line 2") != std::string::npos, "a tab for the indentation is an error (got: " + sError + ")"
    );
    bOk = sea5kg::parse("a: 1\n- b\n", root, sError);
    check(
      !bOk && sError.find("line 2") != std::string::npos,
      "an array item under a mapping is an error (got: " + sError + ")"
    );
    bOk = sea5kg::parse("a: 1\n---\nb: 2\n", root, sError);
    check(!bOk && sError.find("line 2") != std::string::npos, "a second document is an error (got: " + sError + ")");
  }

  // a value made by code: the methods
  {
    check(
      yaml_value().is_scalar() && yaml_value().scalar.empty() && !yaml_value().quoted,
      "a value made by nothing is an empty scalar"
    );
    yaml_value vMap = yaml_value::make_map();
    check(vMap.is_map() && vMap.map.empty(), "make_map");
    vMap.set("a", yaml_value::make_string("x"));
    vMap.set("b", yaml_value::make_number(5));
    vMap.set("a", yaml_value::make_string("y"));
    check(
      vMap.is_map() && vMap.map.size() == 2 && vMap.find("a") != NULL && vMap.find("a")->scalar == "y" &&
        vMap.find("b") != NULL && vMap.find("b")->scalar == "5" && !vMap.find("b")->quoted,
      "set appends the element, or replaces it"
    );
    check(vMap.remove("b") && !vMap.remove("b") && vMap.find("b") == NULL && vMap.map.size() == 1, "remove");
    yaml_value vCopy = vMap; // a value is copied as it is
    vCopy.find("a")->scalar = "z";
    check(vMap.find("a")->scalar == "y", "a copy is a copy");
    yaml_value vSeq = yaml_value::make_sequence();
    vSeq.seq.push_back(yaml_value::make_number(1));
    vSeq.seq.push_back(yaml_value::make_string("2"));
    check(
      vSeq.is_sequence() && vSeq.seq.size() == 2 && vSeq.seq[0].scalar == "1" && !vSeq.seq[0].quoted &&
        vSeq.seq[1].quoted,
      "make_sequence, make_string, make_number"
    );
    // a string is a string
    long long nNumber = 0;
    check(!yaml_value::make_string("1234").to_long_long(nNumber), "a string that looks like a number is not a number");
    // an integer, or not
    yaml_value vInt;
    vInt.scalar = "-12";
    check(vInt.to_long_long(nNumber) && nNumber == -12, "an integer with a sign");
    vInt.scalar = "9223372036854775807";
    check(vInt.to_long_long(nNumber) && nNumber == 9223372036854775807LL, "the biggest integer");
    vInt.scalar = "9223372036854775808";
    check(!vInt.to_long_long(nNumber), "too big for an integer");
    vInt.scalar = "12a";
    check(!vInt.to_long_long(nNumber), "not an integer: a letter in it");
    vInt.scalar = " 12";
    check(!vInt.to_long_long(nNumber), "not an integer: a space in front");
    vInt.scalar = "";
    check(!vInt.to_long_long(nNumber), "not an integer: nothing");
    vInt.scalar = "12";
    vInt.quoted = true;
    check(!vInt.to_long_long(nNumber), "not an integer: quoted");
    // set on a scalar makes a mapping of it; find on a scalar gives NULL
    yaml_value vScalar = yaml_value::make_string("x");
    vScalar.set("k", yaml_value::make_number(1));
    check(vScalar.is_map() && vScalar.find("k") != NULL, "set makes a mapping of the value");
    check(yaml_value::make_string("x").find("x") == NULL, "find on a scalar gives NULL");
  }

  // to_string: the exact text — every key and every string in double quotes, a number as it
  // is, a mapping two spaces deeper than its key, an array on the lines of its key
  {
    yaml_value root = yaml_value::make_map();
    root.set("name", yaml_value::make_string("demo"));
    root.set("port", yaml_value::make_number(9999));
    root.set("host", yaml_value::make_string("127.0.0.1"));
    yaml_value list = yaml_value::make_sequence();
    list.seq.push_back(yaml_value::make_string("a"));
    list.seq.push_back(yaml_value::make_number(1));
    yaml_value item = yaml_value::make_map();
    item.set("k", yaml_value::make_string("v"));
    list.seq.push_back(item);
    yaml_value inner = yaml_value::make_sequence();
    inner.seq.push_back(yaml_value::make_string("x"));
    list.seq.push_back(inner);
    list.seq.push_back(yaml_value::make_map());
    list.seq.push_back(yaml_value::make_sequence());
    list.seq.push_back(yaml_value()); // nothing
    root.set("list", list);
    yaml_value server = yaml_value::make_map();
    server.set("host", yaml_value::make_string("localhost"));
    yaml_value ports = yaml_value::make_sequence();
    ports.seq.push_back(yaml_value::make_number(1));
    ports.seq.push_back(yaml_value::make_number(2));
    server.set("ports", ports);
    yaml_value nested = yaml_value::make_map();
    nested.set("deep", yaml_value::make_string("x"));
    server.set("nested", nested);
    server.set("none", yaml_value::make_map());
    server.set("none2", yaml_value::make_sequence());
    root.set("server", server);
    root.set("flag", yaml_value::make_string("yes"));
    std::string sExpected = ""
                            "\"name\": \"demo\"\n"
                            "\"port\": 9999\n"
                            "\"host\": \"127.0.0.1\"\n"
                            "\"list\":\n"
                            "- \"a\"\n"
                            "- 1\n"
                            "- \n"
                            "  \"k\": \"v\"\n"
                            "- \n"
                            "  - \"x\"\n"
                            "- {}\n"
                            "- []\n"
                            "- \n"
                            "\"server\":\n"
                            "  \"host\": \"localhost\"\n"
                            "  \"ports\":\n"
                            "  - 1\n"
                            "  - 2\n"
                            "  \"nested\":\n"
                            "    \"deep\": \"x\"\n"
                            "  \"none\": {}\n"
                            "  \"none2\": []\n"
                            "\"flag\": \"yes\"\n";
    std::string sText = sea5kg::to_string(root);
    check(sText == sExpected, "a document made by code, as it is written:\n" + sText);
    check(sea5kg::to_string(yaml_value::make_map()) == "{}\n", "an empty mapping is {}");
    check(sea5kg::to_string(yaml_value::make_sequence()) == "[]\n", "an empty array is []");
    check(sea5kg::to_string(yaml_value::make_string("x")) == "\"x\"\n", "a string as the root");
    check(sea5kg::to_string(yaml_value::make_number(5)) == "5\n", "a number as the root");
  }

  // quote: a double quoted scalar with the escapes
  {
    check(sea5kg::quote("abc") == "\"abc\"", "quote: a text");
    check(
      sea5kg::quote("a\"b\\c\nd\re\tf") == "\"a\\\"b\\\\c\\nd\\re\\tf\"",
      "quote: a quote, a backslash, a line break, a return, a tab (got " + shown(sea5kg::quote("a\"b\\c\nd\re\tf")) +
        ")"
    );
    check(
      sea5kg::quote(std::string("\x01\x7f")) == "\"\\x01\\x7f\"",
      "quote: a control character (got " + shown(sea5kg::quote(std::string("\x01\x7f"))) + ")"
    );
    check(sea5kg::quote("\xC3\x89\xD0\xBF") == "\"\xC3\x89\xD0\xBF\"", "quote: utf-8 as it is");
    check(
      sea5kg::quote("\xC2\x85") == "\"\\u0085\"",
      "quote: U+0085, a line break for a YAML reader (got " + shown(sea5kg::quote("\xC2\x85")) + ")"
    );
    check(sea5kg::quote("\xC2\xA0") == "\"\xC2\xA0\"", "quote: U+00A0 as it is");
    check(
      sea5kg::quote("\xEF\xBB\xBF") == "\"\\ufeff\"",
      "quote: the byte order mark (got " + shown(sea5kg::quote("\xEF\xBB\xBF")) + ")"
    );
    check(
      sea5kg::quote("\xFF") == "\"\\xff\"", "quote: a byte that is not utf-8 (got " + shown(sea5kg::quote("\xFF")) + ")"
    );
    // it is the code point U+00FF for a reader: a byte that is not utf-8 does not come back
    yaml_value vByte;
    std::string sByteError;
    check(
      sea5kg::parse("a: \"\\xFF\"\n", vByte, sByteError) && vByte.find("a") != NULL &&
        vByte.find("a")->scalar == "\xC3\xBF",
      "a hex escape is a code point: U+00FF is read as utf-8"
    );
  }

  // what is written is read back as the same values — with everything a string may hold, in
  // the keys too
  {
    yaml_value root = yaml_value::make_map();
    const char *aTexts[] = {
      "",
      "1234",
      "null",
      "yes",
      "- x",
      "a: b",
      "x #y",
      "a\tb",
      "a\nb",
      "a\"b\\c",
      "\x01",
      "\xC3\x89\xD0\xBF",
      "\xC2\x85",
      "\xC2\xA0",
      "\xEF\xBB\xBF",
      "\xF0\x9F\x98\x80",
      " true",
      "12:30"
    };
    int nTexts = sizeof(aTexts) / sizeof(aTexts[0]);
    for (int i = 0; i < nTexts; i++) {
      root.set(aTexts[i], yaml_value::make_string(aTexts[i]));
    }
    yaml_value inner = yaml_value::make_map();
    inner.set("deep", yaml_value::make_string("x"));
    root.set("map", inner);
    yaml_value seq = yaml_value::make_sequence();
    for (int i = 0; i < nTexts; i++) {
      seq.seq.push_back(yaml_value::make_string(aTexts[i]));
    }
    seq.seq.push_back(inner);
    root.set("seq", seq);
    std::string sText = sea5kg::to_string(root);
    yaml_value again;
    std::string sError;
    bool bParsed = sea5kg::parse(sText, again, sError);
    check(bParsed, "the written document is read: " + sError);
    if (!bParsed) {
      return testResult();
    }
    check(sea5kg::to_string(again) == sText, "written once more, the text is the same");
    for (int i = 0; i < nTexts; i++) {
      const yaml_value *pValue = again.find(aTexts[i]);
      check(
        pValue != NULL && pValue->is_scalar() && pValue->quoted && pValue->scalar == aTexts[i],
        std::string("the key and the value '") + shown(aTexts[i]) + "' are read back as they were set"
      );
    }
    check(again.find("map") != NULL && again.find("map")->find("deep") != NULL, "a mapping in the document");
    check(
      again.find("seq") != NULL && again.find("seq")->seq.size() == static_cast<size_t>(nTexts + 1),
      "an array in the document"
    );
    if (again.find("seq") != NULL && again.find("seq")->seq.size() == static_cast<size_t>(nTexts + 1)) {
      for (int i = 0; i < nTexts; i++) {
        check(
          again.find("seq")->seq[i].scalar == aTexts[i], std::string("the item '") + shown(aTexts[i]) + "' of the array"
        );
      }
    }
  }

  // the snapshot of 18000 files: read, written back as it was, in a fraction of a second
  {
    const int nFiles = 18000;
    std::string sText = snapshot(nFiles);
    std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
    yaml_value root;
    std::string sError;
    bool bParsed = sea5kg::parse(sText, root, sError);
    double nReadMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    check(bParsed, "the snapshot is read: " + sError);
    check(nReadMs < 3000.0, "18000 entries are read in less than 3 seconds (took " + std::to_string(nReadMs) + " ms)");
    if (bParsed) {
      check(root.is_map() && root.map.size() == static_cast<size_t>(nFiles), "the snapshot has 18000 keys");
      t0 = std::chrono::steady_clock::now();
      std::string sWritten = sea5kg::to_string(root);
      double nWriteMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
      check(sWritten == sText, "the snapshot is written back as it was");
      check(
        nWriteMs < 3000.0, "18000 entries are written in less than 3 seconds (took " + std::to_string(nWriteMs) + " ms)"
      );
      const yaml_value *pFile = root.find("src/dir54/file_17999.cpp");
      long long nSize = 0;
      check(
        pFile != NULL && pFile->find("size") != NULL && pFile->find("size")->to_long_long(nSize) && nSize == 17999 &&
          pFile->find("md5") != NULL && pFile->find("md5")->quoted && pFile->find("md5")->scalar == "464f",
        "a file of the snapshot"
      );
    }
  }

  return testResult();
}
