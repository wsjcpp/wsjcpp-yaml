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

// What a program does with its file of settings, over every file the library reads (data/fixed
// and the corpus): the document is read, a value is changed and an element is added by code,
// it is written, read again and written again - and the two texts are the same, and the change
// is read back as it was set. So a document of any shape, once written by the library, stays
// as it is through every change

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <sea5kg_yaml.h>

#include "helpers.h"
#include "test_corpus_files.h" // made by cmake: the list of the files of the corpus
#include "test_fixed_files.h"  // made by cmake: the list of the files of fixed

static bool readFile(const std::string &sFilepath, std::string &sContent) {
  std::ifstream file_(sFilepath.c_str(), std::ios::binary);
  if (!file_) {
    return false;
  }
  sContent = std::string(std::istreambuf_iterator<char>(file_), std::istreambuf_iterator<char>());
  return true;
}

// the way to a node of the document: a name of a map, or an index of an array
struct PathStep {
  bool bIndex;
  int nIndex;
  std::string sName;
};

typedef std::vector<PathStep> Path;

// the way to the first value of the document (depth first, in the order of the file)
static bool firstValue(sea5kg::yaml_node *pNode, Path &path) {
  if (pNode->is_value()) {
    return true;
  }
  if (pNode->is_map()) {
    std::vector<std::string> vKeys = pNode->get_keys();
    for (size_t i = 0; i < vKeys.size(); i++) {
      PathStep step;
      step.bIndex = false;
      step.sName = vKeys[i];
      path.push_back(step);
      if (firstValue(pNode->get_element(vKeys[i]), path)) {
        return true;
      }
      path.pop_back();
    }
  } else if (pNode->is_array()) {
    for (int i = 0; i < pNode->get_length(); i++) {
      PathStep step;
      step.bIndex = true;
      step.nIndex = i;
      path.push_back(step);
      if (firstValue(pNode->get_element(i), path)) {
        return true;
      }
      path.pop_back();
    }
  }
  return false;
}

// the node the way leads to; NULL when there is no such node
static sea5kg::yaml_node *nodeAt(sea5kg::yaml_node *pRoot, const Path &path) {
  sea5kg::yaml_node *pNode = pRoot;
  for (size_t i = 0; i < path.size() && pNode != NULL; i++) {
    pNode = path[i].bIndex ? pNode->get_element(path[i].nIndex) : pNode->get_element(path[i].sName);
  }
  return pNode;
}

static const char *S_CHANGED = "changed by code: 100%\nand a tab\there";
static const char *S_ADDED = "added by code";

// One file, in the form the library writes it (sText): the document is read, a value is
// changed and an element is added, it is written (sWritten gets it), and the checks are made
// on what is read back from the written text
static void checkChanged(const std::string &sName, const std::string &sText, int &nChanged) {
  std::string sError;
  std::string sWritten;
  Path path;
  int nAddedTo = 0; // 1: an element was added to a map (the root), 2: an item was added to an array
  bool bRootChanged = false;
  bool bOk = false;
  try {
    sea5kg::yaml yaml;
    bOk = yaml.load_from_string(sName, sText, sError);
    if (bOk) {
      sea5kg::yaml_node *pRoot = yaml.get_root();
      if (pRoot->is_value()) {
        pRoot->set_value(S_CHANGED); // the root of the document is a scalar
        bRootChanged = true;
      } else {
        firstValue(pRoot, path);
        if (!path.empty()) {
          nodeAt(pRoot, path)->set_value(S_CHANGED);
        }
        if (pRoot->is_map()) {
          pRoot->set_element_value("added_by_code", S_ADDED);
          nAddedTo = 1;
        } else if (pRoot->is_array()) {
          pRoot->append_element_value(S_ADDED);
          nAddedTo = 2;
        }
      }
      bOk = yaml.save_to_string(sWritten, sError);
    }
  } catch (const std::exception &e) {
    bOk = false;
    sError = std::string("an exception from the library: ") + e.what();
  }
  if (!bOk) {
    check(false, sName + ": could not change the document: " + sError + "\n" + sWritten);
    return;
  }

  // the written text is read again: the change is there, as it was set
  sea5kg::yaml again;
  bool bLoaded = again.load_from_string(sName + " (changed)", sWritten, sError);
  check(bLoaded, sName + ": could not read the changed document: " + sError + "\n" + sWritten);
  if (!bLoaded) {
    return;
  }
  sea5kg::yaml_node *pNode =
    bRootChanged ? again.get_root() : (path.empty() ? NULL : nodeAt(again.get_root(), path));
  if (pNode != NULL) {
    check(
      pNode->is_value() && pNode->get_value() == S_CHANGED,
      sName + ": the changed value is read back as it was set (got '" +
        shown(pNode->is_value() ? pNode->get_value() : "<not a value>") + "')\n" + sWritten
    );
  }
  if (nAddedTo == 1) {
    checkValue(again, "added_by_code", S_ADDED);
  } else if (nAddedTo == 2) {
    int nLength = again.get_root()->get_length();
    check(
      nLength > 0 && again.get_root()->get_element(nLength - 1)->get_value() == S_ADDED,
      sName + ": the added item is read back as it was set"
    );
  }
  // and written again it is the same text
  std::string sWrittenAgain;
  bool bSavedAgain = again.save_to_string(sWrittenAgain, sError);
  check(
    bSavedAgain && sWrittenAgain == sWritten,
    sName + ": written once more, the text changed.\n----- once\n" + sWritten + "-----\nonce more:\n" + sWrittenAgain +
      "-----"
  );
  nChanged++;
}

static void checkDirectory(const std::string &sDir, const char *aFiles[], const char *sWhat, int &nChanged) {
  for (int i = 0; aFiles[i] != NULL; i++) {
    std::string sRelativePath = aFiles[i];
    std::string sText;
    if (!readFile(sDir + "/" + sRelativePath, sText)) {
      check(false, "could not read " + sRelativePath);
      continue;
    }
    // the form the library writes the file in: the expected text next to it, when there is one
    std::string sExpectedText;
    std::string sExpectedPath = sDir + "/" + sRelativePath.substr(0, sRelativePath.length() - 4) + ".expected.yml";
    std::string sWrittenForm = readFile(sExpectedPath, sExpectedText) ? sExpectedText : sText;
    // the corpus holds files the library can not read yet: they are skipped
    sea5kg::yaml yaml;
    std::string sError;
    if (!yaml.load_from_string(sRelativePath, sWrittenForm, sError)) {
      continue;
    }
    checkChanged(std::string(sWhat) + "/" + sRelativePath, sWrittenForm, nChanged);
  }
}

int main() {
  int nChanged = 0;
  checkDirectory(get_tests_source_dir() + "/data/fixed", FIXED_FILES, "fixed", nChanged);
  checkDirectory(get_tests_source_dir() + "/data/corpus", CORPUS_FILES, "corpus", nChanged);
  check(
    nChanged >= 20, "at least the files of fixed were changed and written back (got " + std::to_string(nChanged) + ")"
  );
  std::cout << "changed by code, written, read and written again: " << nChanged << " file(s)" << std::endl;
  return testResult();
}
