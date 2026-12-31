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

// A big document: the snapshot of a project of 18000 files (the client of bo sends such a
// one to the server). It is read in a fraction of a second — a map keeps an index of its
// elements, so to look an element up is not a walk over all of them

#include <chrono>
#include <iostream>
#include <sstream>
#include <string>
#include <sea5kg_yaml.h>

#include "helpers.h"

static std::string keyOf(int i) {
  std::ostringstream sKey;
  sKey << "src/dir" << (i % 97) << "/file_" << i << ".cpp";
  return sKey.str();
}

static std::string snapshot(int nFiles) {
  std::ostringstream sOut;
  for (int i = 0; i < nFiles; i++) {
    sOut << "\"" << keyOf(i) << "\":\n"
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

static double msSince(const std::chrono::steady_clock::time_point &t0) {
  return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

int main() {
  const int nFiles = 18000;
  std::string sText = snapshot(nFiles);
  std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
  wsjcpp::WsjcppYaml yaml;
  std::string sError;
  bool bLoaded = yaml.loadFromString("snapshot.yml", sText, sError);
  double nReadMs = msSince(t0);
  check(bLoaded, "the snapshot is read: " + sError);
  check(nReadMs < 3000.0, "18000 entries are read in less than 3 seconds (took " + std::to_string(nReadMs) + " ms)");
  if (!bLoaded) {
    return testResult();
  }
  check(yaml.getRoot()->getKeys().size() == static_cast<size_t>(nFiles), "the snapshot has 18000 keys");

  // a look-up of every element
  t0 = std::chrono::steady_clock::now();
  int nFound = 0;
  for (int i = 0; i < nFiles; i++) {
    wsjcpp::WsjcppYamlNode *pFile = yaml.getRoot()->find_element(keyOf(i));
    if (pFile != NULL && pFile->getElement("size")->getValue() == std::to_string(i)) {
      nFound++;
    }
  }
  double nLookupsMs = msSince(t0);
  check(nFound == nFiles, "every element is found with its value");
  check(nLookupsMs < 1000.0, "18000 look-ups take less than a second (took " + std::to_string(nLookupsMs) + " ms)");
  check(yaml.getRoot()->find_element("src/no-such-file.cpp") == NULL, "an element that is not there: NULL");

  // written back
  t0 = std::chrono::steady_clock::now();
  std::string sWritten;
  bool bSaved = yaml.saveToString(sWritten, sError);
  double nWriteMs = msSince(t0);
  check(
    bSaved && nWriteMs < 3000.0,
    "the snapshot is written in less than 3 seconds (took " + std::to_string(nWriteMs) + " ms)"
  );
  check(sWritten == sText, "written back, the snapshot is the text it was read from");

  // a document with a key twice, far from each other, is still refused at once
  std::string sTwice = snapshot(100) + "\"" + keyOf(50) + "\":\n  \"size\": 1\n";
  wsjcpp::WsjcppYaml twice;
  bool bTwiceLoaded = twice.loadFromString("twice.yml", sTwice, sError);
  check(
    !bTwiceLoaded && sError.find("already there, on the line 401") != std::string::npos,
    "a key twice in a big document: refused with both lines (got: " + sError + ")"
  );

  std::cout << "18000 entries: read in " << std::to_string(nReadMs) << " ms, 18000 look-ups in "
            << std::to_string(nLookupsMs) << " ms, written in " << std::to_string(nWriteMs) << " ms" << std::endl;
  return testResult();
}
