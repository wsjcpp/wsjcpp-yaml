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

// What PyYAML writes (yaml.dump with its defaults) is read as PyYAML reads it: the files are
// made by gen.py of the corpus and lie in data/fixed/pyyaml (oracle.py compared them)

#include <iostream>
#include <string>
#include <sea5kg_yaml.h>

#include "helpers.h"

static bool loadFixed(sea5kg::yaml &yaml, const std::string &name) {
  std::string sError;
  bool bLoaded = yaml.load_from_file(find_test_data_file("data/fixed/pyyaml/" + name), sError);
  check(bLoaded, name + ": could not read: " + sError);
  return bLoaded;
}

int main() {
  // the config.yml of the client of bo, as the python version of bo wrote it
  {
    sea5kg::yaml yaml;
    if (loadFixed(yaml, "config.yml")) {
      checkValue(yaml, "bo_version", "v0.2.2");
      sea5kg::yaml_node *pWorkdirs = yaml.get_root()->get_element("workdirs");
      check(pWorkdirs->is_map() && pWorkdirs->get_keys().size() == 2, "config.yml: two working directories");
      sea5kg::yaml_node *pDir = pWorkdirs->get_element("/home/user/develop/bo");
      sea5kg::yaml_node *pCommands = pDir->get_element("commands");
      check(
        pCommands->is_array() && pCommands->get_length() == 4 && pCommands->get_element(0)->get_value() == "make -j8" &&
          pCommands->get_element(1)->get_value() == "echo \"hello world\"" &&
          pCommands->get_element(2)->get_value() == "cd build && ./run: debug #x" &&
          pCommands->get_element(3)->get_value() == "C:\\Windows\\System32",
        "config.yml: the commands of the directory"
      );
      sea5kg::yaml_node *pIgnore = pDir->get_element("ignore");
      check(
        pIgnore->is_array() && pIgnore->get_length() == 7 && pIgnore->get_element(0)->get_value() == "*.o" &&
          pIgnore->get_element(3)->get_value() == "!keep.txt" && pIgnore->get_element(4)->get_value() == "[abc]*.log" &&
          pIgnore->get_element(5)->get_value() == "a\\*b" && pIgnore->get_element(6)->get_value() == "it's*",
        "config.yml: the patterns to ignore"
      );
      sea5kg::yaml_node *pBase = pDir->get_element("servers")->get_element("base");
      check(
        pBase->get_element("host")->get_value() == "127.0.0.1" && pBase->get_element("port")->get_value() == "4319" &&
          pBase->get_element("tls_impl")->get_value() == "openssl" &&
          pBase->get_element("tls_fingerprint")->get_value().length() == 64,
        "config.yml: the server"
      );
      check(
        pWorkdirs->get_element("C:\\Users\\sea\\proj")->get_element("ignore")->is_array() &&
          pWorkdirs->get_element("C:\\Users\\sea\\proj")->get_element("ignore")->get_length() == 0 &&
          pWorkdirs->get_element("C:\\Users\\sea\\proj")->get_element("servers")->is_map() &&
          pWorkdirs->get_element("C:\\Users\\sea\\proj")->get_element("servers")->get_keys().empty(),
        "config.yml: an empty list and an empty mapping of a directory"
      );
      // and written back it is the same file
      std::string sWritten;
      std::string sError;
      bool bSaved = yaml.save_to_string(sWritten, sError);
      std::string sFile = find_test_data_file("data/fixed/pyyaml/config.yml");
      std::ifstream file_(sFile.c_str());
      std::string sOriginal((std::istreambuf_iterator<char>(file_)), std::istreambuf_iterator<char>());
      check(bSaved && sWritten == sOriginal, "config.yml: written back it is the file itself");
    }
  }
  // the same with the keys of the directories in double quotes
  {
    sea5kg::yaml yaml;
    if (loadFixed(yaml, "config_quoted.yml")) {
      checkValue(yaml, "bo_version", "v0.2.2");
      sea5kg::yaml_node *pWorkdirs = yaml.get_root()->get_element("workdirs");
      check(
        pWorkdirs->has_element("/home/user/develop/bo") && pWorkdirs->has_element("C:\\Users\\sea\\proj"),
        "config_quoted.yml: the quoted keys are read (a backslash in double quotes is escaped)"
      );
    }
  }
  // the escapes
  {
    sea5kg::yaml yaml;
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
    sea5kg::yaml yaml;
    if (loadFixed(yaml, "scalars.yml")) {
      checkValue(yaml, "url", "http://host:8080/path");
      checkValue(yaml, "big", "12345678901234567890");
      checkValue(yaml, "none", "null");
      checkValue(yaml, "true", "true"); // the keys are quoted in the file: they are not booleans there
      checkValue(yaml, "false", "false");
      checkValue(yaml, "exp", "1000.0");
      check(
        yaml.get_root()->get_element("empty_list")->is_array() &&
          yaml.get_root()->get_element("empty_list")->get_length() == 0 &&
          yaml.get_root()->get_element("empty_map")->is_map() &&
          yaml.get_root()->get_element("empty_map")->get_keys().empty(),
        "scalars.yml: an empty list and an empty mapping are an array and a mapping without elements"
      );
      sea5kg::yaml_node *pC =
        yaml.get_root()->get_element("nested")->get_element("a")->get_element("b")->get_element("c");
      check(
        pC->is_array() && pC->get_length() == 4 && pC->get_element(0)->get_value() == "1" &&
          pC->get_element(3)->get_element("d")->get_value() == "e",
        "scalars.yml: a list of scalars and of a mapping, under three keys"
      );
    }
    sea5kg::yaml quoted;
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
    sea5kg::yaml yaml;
    if (loadFixed(yaml, "longkey.yml")) {
      std::string sLongKey(130, 'k');
      checkValue(yaml, sLongKey.c_str(), "value");
      sea5kg::yaml_node *pDir = yaml.get_root()->get_element("/home/user/project/" + std::string(110, 'x'));
      check(
        pDir->is_map() && pDir->get_element("host")->get_value() == "127.0.0.1" &&
          pDir->get_element("port")->get_value() == "4319",
        "longkey.yml: the value of the long key is a mapping whose first entry stood on the line of the ':'"
      );
    }
  }
  // a sequence on the indent of its key, of mappings (issue 33 of sea5kg-yaml)
  {
    sea5kg::yaml yaml;
    if (loadFixed(yaml, "issue_33_sequences_at_parent_indent.yml")) {
      sea5kg::yaml_node *pFirst = yaml.get_root()->get_element("2021-10-08");
      check(
        pFirst->is_array() && pFirst->get_length() == 4 &&
          pFirst->get_element(0)->get_element("code")->get_value() == "300209" &&
          pFirst->get_element(0)->get_element("focusstr")->get_value() == "" &&
          pFirst->get_element(3)->get_element("code")->get_value() == "300288",
        "issue 33: the array on the indent of its key, of mappings"
      );
      check(
        yaml.get_root()->get_element("2021-10-11")->is_array() &&
          yaml.get_root()->get_element("2021-10-11")->get_length() == 4,
        "issue 33: the second date"
      );
    }
  }
  // the snapshot of the client of bo: every key in double quotes, the files of a project
  {
    sea5kg::yaml yaml;
    if (loadFixed(yaml, "snapshot_small.yml")) {
      sea5kg::yaml_node *pFile = yaml.get_root()->get_element("src/dir1/file_1.cpp");
      check(
        pFile->is_map() && pFile->get_element("md5")->get_value() == "00000000000000000000000000000001" &&
          pFile->get_element("required_sync")->get_value() == "UPDATE" && pFile->get_element("size")->get_value() == "1" &&
          pFile->get_element("mode")->get_value() == "420",
        "snapshot_small.yml: one file of the snapshot"
      );
      check(yaml.get_root()->get_keys().size() == 3, "snapshot_small.yml: three files");
    }
  }
  return testResult();
}
