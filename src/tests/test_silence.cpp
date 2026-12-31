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

// The library is silent: it prints nothing to stdout and to stderr — its messages go to the
// logger set with set_logger, when there is one. And the parser does not throw: whatever a file
// holds, the answer is true or false with sError (the name of the file, the number of the line,
// what is wrong). It is tried on the documents cut, pierced and shortened in every place

#include <cstdio>
#include <iostream>
#include <sea5kg_yaml.h>
#include <sstream>
#include <string>
#include <vector>

#include "helpers.h"

// keeps what the library prints
class Captured {
public:
  Captured() {
    m_pOldOut = std::cout.rdbuf(m_cout.rdbuf());
    m_pOldErr = std::cerr.rdbuf(m_cerr.rdbuf());
  }
  ~Captured() {
    std::cout.rdbuf(m_pOldOut);
    std::cerr.rdbuf(m_pOldErr);
  }
  std::string printed() const {
    return m_cout.str() + m_cerr.str();
  }

private:
  std::streambuf *m_pOldOut;
  std::streambuf *m_pOldErr;
  std::ostringstream m_cout;
  std::ostringstream m_cerr;
};

// counts the messages of the library
class Counter : public sea5kg::yaml_logger {
public:
  Counter() : nErr(0), nWarn(0), nInfo(0), nThrow(0) {
  }
  void err(const std::string &TAG, const std::string &sMessage) override {
    nErr++;
  }
  void throw_err(const std::string &TAG, const std::string &sMessage) override {
    nThrow++;
  }
  void warn(const std::string &TAG, const std::string &sMessage) override {
    nWarn++;
  }
  void info(const std::string &TAG, const std::string &sMessage) override {
    nInfo++;
  }
  int nErr;
  int nWarn;
  int nInfo;
  int nThrow;
};

static const std::string S_GOOD_DOCUMENTS[] = {
  "a: 1\nb: two\n",
  "list:\n  - one\n  - two\nmap:\n  key: \"quoted \\\"value\\\"\"\n  other: 'it''s'\n",
  "# a comment\n\nmap: # with a comment\n  - name: one\n    x: 1\n  - name: two\n\n  -\n    nested: no\n",
  "? " + std::string(130, 'k') + "\n: value\n",
  "\"\\u043A\\u043B\\u044E\\u0447\": [1, 2, 3]\nflow: {a: 1}\nempty: {}\n",
  "---\n- - 1\n  - 2\n- - 3\n...\n",
};

// A document goes through the library: false when it threw or printed something. bLoaded and
// sError say what the library made of it
static bool tryDocument(const std::string &sText, const std::string &sName, bool &bLoaded, std::string &sError) {
  Captured captured;
  bLoaded = false;
  sError = "<nothing>";
  bool bThrew = false;
  try {
    sea5kg::yaml yaml;
    bLoaded = yaml.load_from_string(sName, sText, sError);
    if (bLoaded) {
      std::string sWritten;
      yaml.save_to_string(sWritten, sError);
      // and once more: what was written back is read and written again
      sea5kg::yaml again;
      bLoaded = again.load_from_string(sName + " (written back)", sWritten, sError);
      if (bLoaded) {
        std::string sWrittenAgain;
        again.save_to_string(sWrittenAgain, sError);
      }
    }
  } catch (const std::exception &e) {
    bThrew = true;
    sError = std::string("the library threw: ") + e.what();
  }
  std::string sPrinted = captured.printed();
  if (bThrew || !sPrinted.empty()) {
    check(
      false, "'" + sName + "': the library " + (bThrew ? "threw" : "printed") + ": " + (bThrew ? sError : sPrinted)
    );
    return false;
  }
  return true;
}

int main() {
  // the results of the blocks with a Captured: its checks run after it is gone (a Captured that
  // is alive swallows the lines of the failed checks too)
  bool bNotFound = false;
  bool bWritten = false;
  bool bNotWritten = false;
  bool bSilent = false;
  bool bToLogger = false;
  bool bThrewAndQuiet = false;
  bool bPrinted = false;

  // the errors of a file: false, the error names the file and the line, nothing is printed
  const char *aBad[] = {
    "a: 1\na: 2\n",
    "a:\n\tb: 1\n",
    "a: \"unterminated\n",
    "a: 'unterminated\n",
    "a: \"two\" texts\n",
    "\"./te\"st10\": one\n",
    "? key\nnext: 1\n",
    ": value\n",
    "a: 1\n  b: 2\n",
    "a: 1\njust text\n",
    "a: |x\n  text\n",
    "list:\n- a: 1\n  a: 2\n",
    "a: 1\n---\nb: 2\n",
    "a: [1, 2\n",
    "a: [1 2: 3\n",
  };
  for (unsigned int i = 0; i < sizeof(aBad) / sizeof(aBad[0]); i++) {
    bool bLoaded = true;
    std::string sError;
    if (tryDocument(aBad[i], "bad.yml", bLoaded, sError)) {
      check(
        !bLoaded && sError.find("bad.yml:line ") == 0,
        "a bad document must be refused with its line (got: " + sError + ")"
      );
    }
  }
  // a file that is not there: false, the error names the file, nothing is printed
  {
    Captured captured;
    sea5kg::yaml yaml;
    std::string sError;
    bool bLoaded = yaml.load_from_file("no-such-file-for-the-test.yml", sError);
    bNotFound = !bLoaded && sError.find("no-such-file-for-the-test.yml") != std::string::npos;
    bPrinted = !captured.printed().empty();
  }
  check(bNotFound && !bPrinted, "a file that is not there: false, the error names it, nothing is printed");

  // the good documents: read, written back, read again — nothing is printed
  for (unsigned int i = 0; i < sizeof(S_GOOD_DOCUMENTS) / sizeof(S_GOOD_DOCUMENTS[0]); i++) {
    bool bLoaded = false;
    std::string sError;
    if (tryDocument(S_GOOD_DOCUMENTS[i], "good.yml", bLoaded, sError)) {
      check(bLoaded, "a good document must be read (got: " + sError + ")");
    }
  }
  // a file is written and read back: nothing is printed; a file in a directory that is not
  // there: false
  {
    Captured captured;
    sea5kg::yaml yaml;
    std::string sError;
    bool bLoaded = yaml.load_from_string("file.yml", "a: 1\n", sError);
    std::string sFile = "test_silence_written.yml";
    bool bSaved = bLoaded && yaml.save_to_file(sFile, sError);
    std::string sContent;
    bool bRead = bSaved && sea5kg::yaml::readTextFile(sFile, sContent, sError);
    bool bRemoved = std::remove(sFile.c_str()) == 0;
    bWritten = bRead && sContent == "a: 1\n\n" && bRemoved; // the library ends a file with an empty line
    bNotWritten = bLoaded && !yaml.save_to_file("no-such-directory-for-the-test/out.yml", sError) && !sError.empty();
    bPrinted = !captured.printed().empty();
  }
  check(
    bWritten && bNotWritten && !bPrinted,
    "a file is written and read back (and removed after), a file in a directory that is not there is not written, "
    "and nothing is printed"
  );

  // the cursor: the size of what is not an array is 0
  {
    sea5kg::yaml yaml;
    std::string sError;
    yaml.load_from_string("cursor.yml", "a: 1\nlist:\n  - one\n", sError);
    check(
      yaml["list"].size() == 1 && yaml["a"].size() == 0 && yaml["no-such-key"].size() == 0,
      "the cursor: the size of an array, and 0 for a value and for a key that is not there"
    );
  }
  // the messages of the library go to the logger; without one they are not printed
  {
    Captured captured;
    sea5kg::yaml yaml;
    yaml.err("TAG", "an error");
    yaml.warn("TAG", "a warning");
    yaml.info("TAG", "an information");
    bSilent = captured.printed().empty();
    Counter counter;
    yaml.set_logger(&counter);
    yaml.err("TAG", "an error");
    yaml.warn("TAG", "a warning");
    yaml.info("TAG", "an information");
    bToLogger = counter.nErr == 1 && counter.nWarn == 1 && counter.nInfo == 1 && captured.printed().empty();
    yaml.throw_err("TAG", "a critical error"); // the logger decides here: this one only counts
    bToLogger = bToLogger && counter.nThrow == 1;
    yaml.set_logger(NULL);
    bool bThrew = false;
    try {
      yaml.throw_err("TAG", "a critical error");
    } catch (const std::runtime_error &) {
      bThrew = true;
    }
    bThrewAndQuiet = bThrew && captured.printed().empty();
  }
  check(bSilent, "without a logger the messages of the library are not printed");
  check(bToLogger, "with a logger the messages of the library go to it");
  check(bThrewAndQuiet, "throw_err without a logger throws, and prints nothing");

  // every cut, every hole and every added character: the library does not throw and prints
  // nothing; a document it can not read is refused with its line
  const char *aInsert[] = {":", ": ", "#", " #", "\"", "'", "\\", "-", "- ", "?", "? ", "\n", "\n  ", "\t",
                           "[", "]",  "{", "}",  ",",  "&", "*",  "!", "|",  ">", "%",  "@",  "`"};
  int nTried = 0;
  int nRefused = 0;
  int nRead = 0;
  int nWrongError = 0;
  for (unsigned int d = 0; d < sizeof(S_GOOD_DOCUMENTS) / sizeof(S_GOOD_DOCUMENTS[0]); d++) {
    std::string sDocument = S_GOOD_DOCUMENTS[d];
    for (size_t nCut = 0; nCut <= sDocument.length(); nCut++) {
      bool bLoaded = false;
      std::string sError;
      if (!tryDocument(sDocument.substr(0, nCut), "cut.yml", bLoaded, sError)) {
        return testResult();
      }
      nTried++;
      if (bLoaded) {
        nRead++;
      } else {
        nRefused++;
        if (sError.find("cut.yml:line ") != 0) {
          nWrongError++;
        }
      }
    }
    for (size_t nAt = 0; nAt <= sDocument.length(); nAt++) {
      for (unsigned int k = 0; k < sizeof(aInsert) / sizeof(aInsert[0]); k++) {
        std::string sMutated = sDocument;
        sMutated.insert(nAt, aInsert[k]);
        bool bLoaded = false;
        std::string sError;
        if (!tryDocument(sMutated, "insert.yml", bLoaded, sError)) {
          return testResult();
        }
        nTried++;
        if (bLoaded) {
          nRead++;
        } else {
          nRefused++;
          if (sError.find("insert.yml:line ") != 0) {
            nWrongError++;
          }
        }
      }
      if (nAt < sDocument.length()) {
        std::string sMutated = sDocument;
        sMutated.erase(nAt, 1);
        bool bLoaded = false;
        std::string sError;
        if (!tryDocument(sMutated, "erase.yml", bLoaded, sError)) {
          return testResult();
        }
        nTried++;
        if (bLoaded) {
          nRead++;
        } else {
          nRefused++;
          if (sError.find("erase.yml:line ") != 0) {
            nWrongError++;
          }
        }
      }
    }
  }
  check(
    nWrongError == 0, "every refused document names its file and its line (" + std::to_string(nWrongError) + " do not)"
  );
  std::cout << "tried " << nTried << " documents: " << nRead << " read, " << nRefused
            << " refused, none threw, nothing printed" << std::endl;

  return testResult();
}
