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

// What PyYAML writes (yaml.dump with its defaults) is read as PyYAML reads it: the files are
// made by gen.py of the corpus and lie in data/fixed/pyyaml (oracle.py compared them)

#include <iostream>
#include <string>
#include <wsjcpp_yaml.h>

#include "helpers.h"

static bool loadFixed(wsjcpp::WsjcppYaml &yaml, const std::string &name) {
  std::string sError;
  bool bLoaded = yaml.loadFromFile(find_test_data_file("data/fixed/pyyaml/" + name), sError);
  check(bLoaded, name + ": could not read: " + sError);
  return bLoaded;
}

int main() {
  // the config.yml of the client of bo, as the python version of bo wrote it
  {
    wsjcpp::WsjcppYaml yaml;
    if (loadFixed(yaml, "config.yml")) {
      checkValue(yaml, "bo_version", "v0.2.2");
      wsjcpp::WsjcppYamlNode *pWorkdirs = yaml.getRoot()->getElement("workdirs");
      check(pWorkdirs->isMap() && pWorkdirs->getKeys().size() == 2, "config.yml: two working directories");
      wsjcpp::WsjcppYamlNode *pDir = pWorkdirs->getElement("/home/user/develop/bo");
      wsjcpp::WsjcppYamlNode *pCommands = pDir->getElement("commands");
      check(
        pCommands->isArray() && pCommands->getLength() == 4 && pCommands->getElement(0)->getValue() == "make -j8" &&
          pCommands->getElement(1)->getValue() == "echo \"hello world\"" &&
          pCommands->getElement(2)->getValue() == "cd build && ./run: debug #x" &&
          pCommands->getElement(3)->getValue() == "C:\\Windows\\System32",
        "config.yml: the commands of the directory"
      );
      wsjcpp::WsjcppYamlNode *pIgnore = pDir->getElement("ignore");
      check(
        pIgnore->isArray() && pIgnore->getLength() == 7 && pIgnore->getElement(0)->getValue() == "*.o" &&
          pIgnore->getElement(3)->getValue() == "!keep.txt" && pIgnore->getElement(4)->getValue() == "[abc]*.log" &&
          pIgnore->getElement(5)->getValue() == "a\\*b" && pIgnore->getElement(6)->getValue() == "it's*",
        "config.yml: the patterns to ignore"
      );
      wsjcpp::WsjcppYamlNode *pBase = pDir->getElement("servers")->getElement("base");
      check(
        pBase->getElement("host")->getValue() == "127.0.0.1" && pBase->getElement("port")->getValue() == "4319" &&
          pBase->getElement("tls_impl")->getValue() == "openssl" &&
          pBase->getElement("tls_fingerprint")->getValue().length() == 64,
        "config.yml: the server"
      );
      check(
        pWorkdirs->getElement("C:\\Users\\sea\\proj")->getElement("ignore")->isArray() &&
          pWorkdirs->getElement("C:\\Users\\sea\\proj")->getElement("ignore")->getLength() == 0 &&
          pWorkdirs->getElement("C:\\Users\\sea\\proj")->getElement("servers")->isMap() &&
          pWorkdirs->getElement("C:\\Users\\sea\\proj")->getElement("servers")->getKeys().empty(),
        "config.yml: an empty list and an empty mapping of a directory"
      );
      // and written back it is the same file
      std::string sWritten;
      std::string sError;
      bool bSaved = yaml.saveToString(sWritten, sError);
      std::string sFile = find_test_data_file("data/fixed/pyyaml/config.yml");
      std::ifstream file_(sFile.c_str());
      std::string sOriginal((std::istreambuf_iterator<char>(file_)), std::istreambuf_iterator<char>());
      check(bSaved && sWritten == sOriginal, "config.yml: written back it is the file itself");
    }
  }
  // the same with the keys of the directories in double quotes
  {
    wsjcpp::WsjcppYaml yaml;
    if (loadFixed(yaml, "config_quoted.yml")) {
      checkValue(yaml, "bo_version", "v0.2.2");
      wsjcpp::WsjcppYamlNode *pWorkdirs = yaml.getRoot()->getElement("workdirs");
      check(
        pWorkdirs->hasElement("/home/user/develop/bo") && pWorkdirs->hasElement("C:\\Users\\sea\\proj"),
        "config_quoted.yml: the quoted keys are read (a backslash in double quotes is escaped)"
      );
    }
  }
  // the escapes
  {
    wsjcpp::WsjcppYaml yaml;
    if (loadFixed(yaml, "escapes.yml")) {
      checkValue(yaml, "dq", "a \"quoted\" value, a tab\there, a back\\slash");
      checkValue(
        yaml,
        "uni",
        "\xD0\xBF\xD1\x80\xD0\xBE\xD0\xB1\xD0\xB0probe Gr\xC3\xBC\xC3\x9F"
        "e \xE6\x97\xA5\xE6\x9C\xAC"
      ); // a hex escape is cut by the end of the literal: "\x9Fe" would read one escape
      checkValue(
        yaml,
        "ctrl",
        "line1\nline2\x01"
        "end"
      );
      checkValue(yaml, "path_win", "C:\\dir\\file.txt");
      checkValue(yaml, "backslash_end", "value\\");
      checkValue(yaml, "key with space", "1");
      checkValue(
        yaml, "\xD0\xBA\xD0\xBB\xD1\x8E\xD1\x87", "\xD0\xB7\xD0\xBD\xD0\xB0\xD1\x87\xD0\xB5\xD0\xBD\xD0\xB8\xD0\xB5"
      );
    }
  }
  // the scalars: the numbers, the booleans, the empty collections, what looks like something else
  {
    wsjcpp::WsjcppYaml yaml;
    if (loadFixed(yaml, "scalars.yml")) {
      checkValue(yaml, "url", "http://host:8080/path");
      checkValue(yaml, "big", "12345678901234567890");
      checkValue(yaml, "none", "null");
      checkValue(yaml, "true", "true"); // the keys are quoted in the file: they are not booleans there
      checkValue(yaml, "false", "false");
      checkValue(yaml, "exp", "1000.0");
      check(
        yaml.getRoot()->getElement("empty_list")->isArray() &&
          yaml.getRoot()->getElement("empty_list")->getLength() == 0 &&
          yaml.getRoot()->getElement("empty_map")->isMap() &&
          yaml.getRoot()->getElement("empty_map")->getKeys().empty(),
        "scalars.yml: an empty list and an empty mapping are an array and a mapping without elements"
      );
      wsjcpp::WsjcppYamlNode *pC =
        yaml.getRoot()->getElement("nested")->getElement("a")->getElement("b")->getElement("c");
      check(
        pC->isArray() && pC->getLength() == 4 && pC->getElement(0)->getValue() == "1" &&
          pC->getElement(3)->getElement("d")->getValue() == "e",
        "scalars.yml: a list of scalars and of a mapping, under three keys"
      );
    }
    wsjcpp::WsjcppYaml quoted;
    if (loadFixed(quoted, "singlequote.yml")) {
      checkValue(quoted, "one", "it's");
      checkValue(quoted, "many", "it's a ''quoted'' value");
      checkValue(quoted, "empty", "");
      checkValue(quoted, "looks_null", "null");
      checkValue(quoted, "looks_num", "123");
      checkValue(quoted, "yes", "yes");
    }
  }
  // a key longer than 128 characters: '? key' and ': value' on two lines
  {
    wsjcpp::WsjcppYaml yaml;
    if (loadFixed(yaml, "longkey.yml")) {
      std::string sLongKey(130, 'k');
      checkValue(yaml, sLongKey.c_str(), "value");
      wsjcpp::WsjcppYamlNode *pDir = yaml.getRoot()->getElement("/home/user/project/" + std::string(110, 'x'));
      check(
        pDir->isMap() && pDir->getElement("host")->getValue() == "127.0.0.1" &&
          pDir->getElement("port")->getValue() == "4319",
        "longkey.yml: the value of the long key is a mapping whose first entry stood on the line of the ':'"
      );
    }
  }
  // a sequence on the indent of its key, of mappings (issue 33 of wsjcpp-yaml)
  {
    wsjcpp::WsjcppYaml yaml;
    if (loadFixed(yaml, "issue_33_sequences_at_parent_indent.yml")) {
      wsjcpp::WsjcppYamlNode *pFirst = yaml.getRoot()->getElement("2021-10-08");
      check(
        pFirst->isArray() && pFirst->getLength() == 4 &&
          pFirst->getElement(0)->getElement("code")->getValue() == "300209" &&
          pFirst->getElement(0)->getElement("focusstr")->getValue() == "" &&
          pFirst->getElement(3)->getElement("code")->getValue() == "300288",
        "issue 33: the array on the indent of its key, of mappings"
      );
      check(
        yaml.getRoot()->getElement("2021-10-11")->isArray() &&
          yaml.getRoot()->getElement("2021-10-11")->getLength() == 4,
        "issue 33: the second date"
      );
    }
  }
  // the snapshot of the client of bo: every key in double quotes, the files of a project
  {
    wsjcpp::WsjcppYaml yaml;
    if (loadFixed(yaml, "snapshot_small.yml")) {
      wsjcpp::WsjcppYamlNode *pFile = yaml.getRoot()->getElement("src/dir1/file_1.cpp");
      check(
        pFile->isMap() && pFile->getElement("md5")->getValue() == "00000000000000000000000000000001" &&
          pFile->getElement("required_sync")->getValue() == "UPDATE" && pFile->getElement("size")->getValue() == "1" &&
          pFile->getElement("mode")->getValue() == "420",
        "snapshot_small.yml: one file of the snapshot"
      );
      check(yaml.getRoot()->getKeys().size() == 3, "snapshot_small.yml: three files");
    }
  }
  return testResult();
}
