/*
MIT License

Copyright (c) 2019-2025 wsjcpp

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

// The corpus of YAML files against the library: every file of src/tests/data/corpus is read
// and written back, the results go to WSJCPP_YAML_CORPUS_RESULTS_DIR (the directory of the
// build), where oracle.py compares them with what PyYAML reads in the originals and keeps the
// score (score.txt) — the score may only grow.
//
// The test itself passes when every file is processed, even the ones the library can not read
// yet: a file the library fails on is a line of the index with FAIL, not a red test. So the
// state of the library is in score.txt, in one place, and the progress is seen in its numbers.

#include <chrono>
#include <iomanip>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <wsjcpp_yaml.h>

#include "helpers.h"
#include "test_corpus_files.h" // made by cmake: the list of the files of the corpus

static std::string shown(const std::string &sValue) {
    std::string sRet;
    for (size_t i = 0; i < sValue.length(); i++) {
        unsigned char c = static_cast<unsigned char>(sValue[i]);
        if (c == '\n') {
            sRet += "\\n";
        } else if (c == '\r') {
            sRet += "\\r";
        } else if (c == '\t') {
            sRet += "\\t";
        } else if (c < 0x20 || c == 0x7F) {
            std::stringstream ss;
            ss << "\\x" << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(c);
            sRet += ss.str();
        } else {
            sRet += sValue[i];
        }
    }
    return sRet;
}

static std::string spaces(int n) {
    return std::string(static_cast<size_t>(n), ' ');
}

static std::string quotes(WsjcppYamlQuotes q) {
    return q == WSJCPP_YAML_QUOTES_DOUBLE ? "dq" : q == WSJCPP_YAML_QUOTES_SINGLE ? "sq" : "none";
}

// the tree as the library made it (for a human: the oracle reads the written back file)
static void dump(WsjcppYamlNode *pNode, int nIndent, std::ostream &out) {
    if (pNode == NULL) {
        out << spaces(nIndent) << "<null>\n";
        return;
    }
    if (pNode->isValue()) {
        out << spaces(nIndent) << "value(" << quotes(pNode->getValueQuotes()) << ") '" << shown(pNode->getValue()) << "'\n";
    } else if (pNode->isMap()) {
        out << spaces(nIndent) << "map\n";
        std::vector<std::string> vKeys = pNode->getKeys();
        for (unsigned int i = 0; i < vKeys.size(); i++) {
            WsjcppYamlNode *pElement = pNode->getElement(vKeys[i]);
            out << spaces(nIndent + 2) << "key(" << quotes(pElement->getNameQuotes()) << ") '" << shown(vKeys[i]) << "' ->\n";
            dump(pElement, nIndent + 4, out);
        }
    } else if (pNode->isArray()) {
        out << spaces(nIndent) << "array(" << pNode->getLength() << ")\n";
        for (int i = 0; i < pNode->getLength(); i++) {
            out << spaces(nIndent + 2) << "[" << i << "] ->\n";
            dump(pNode->getElement(i), nIndent + 4, out);
        }
    } else if (pNode->isEmpty()) {
        out << spaces(nIndent) << "<empty>\n";
    } else {
        out << spaces(nIndent) << "<undefined>\n";
    }
}

static bool readFile(const std::string &sFilepath, std::string &sContent) {
    std::ifstream file_(sFilepath.c_str(), std::ios::binary);
    if (!file_) {
        return false;
    }
    sContent = std::string(std::istreambuf_iterator<char>(file_), std::istreambuf_iterator<char>());
    return true;
}

// "pyyaml/config.yml" -> "pyyaml__config"
static std::string stemOf(const std::string &sRelativePath) {
    std::string sRet = sRelativePath;
    for (size_t i = 0; i < sRet.length(); i++) {
        if (sRet[i] == '/') {
            sRet[i] = '_';
            sRet.insert(i, "_");
        }
    }
    size_t nPos = sRet.find_last_of('.');
    return nPos == std::string::npos ? sRet : sRet.substr(0, nPos);
}

int main() {
    std::string sCorpusDir = get_tests_source_dir() + "/data/corpus";
    std::string sResultsDir = WSJCPP_YAML_CORPUS_RESULTS_DIR;
    std::ofstream indexFile((sResultsDir + "/index.txt").c_str());
    if (!indexFile) {
        std::cerr << "FAILED could not create " << sResultsDir << "/index.txt" << std::endl;
        return -1;
    }
    int nProcessed = 0;
    int nNotRead = 0;
    for (int i = 0; CORPUS_FILES[i] != NULL; i++) {
        std::string sRelativePath = CORPUS_FILES[i];
        std::string sStem = stemOf(sRelativePath);
        std::string sText;
        if (!readFile(sCorpusDir + "/" + sRelativePath, sText)) {
            std::cerr << "FAILED could not read " << sRelativePath << std::endl;
            indexFile << sRelativePath << "\tMISSING\t0\tcould not read the file\n";
            nNotRead++;
            continue;
        }
        // the library prints to std::cout / std::cerr today: it is kept for the tree file
        std::ostringstream coutCaptured;
        std::ostringstream cerrCaptured;
        std::streambuf *pOldOut = std::cout.rdbuf(coutCaptured.rdbuf());
        std::streambuf *pOldErr = std::cerr.rdbuf(cerrCaptured.rdbuf());
        std::string sError;
        bool bOk = false;
        std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
        try {
            WsjcppYaml yaml;
            bOk = yaml.loadFromString(sRelativePath, sText, sError);
            std::string sWrittenBack;
            if (bOk) {
                bOk = yaml.saveToString(sWrittenBack, sError);
                std::ofstream outFile((sResultsDir + "/" + sStem + ".out.yml").c_str());
                outFile << sWrittenBack;
            }
            std::ofstream treeFile((sResultsDir + "/" + sStem + ".tree").c_str());
            if (bOk) {
                dump(yaml.getRoot(), 0, treeFile);
            } else {
                treeFile << "not parsed: " << sError << "\n";
            }
            treeFile << "--- what the library printed to stdout/stderr ---\n"
                << coutCaptured.str() << cerrCaptured.str();
        } catch (const std::exception &e) {
            bOk = false;
            sError = std::string("an exception from the library: ") + e.what();
        }
        std::cout.rdbuf(pOldOut);
        std::cerr.rdbuf(pOldErr);
        double nMilliseconds = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - t0).count();
        indexFile << sRelativePath << "\t" << (bOk ? "OK" : "FAIL") << "\t" << nMilliseconds
            << "\t" << shown(sError) << "\n";
        nProcessed++;
    }
    std::cout << "The corpus: " << nProcessed << " files processed, the results are in " << sResultsDir << std::endl;
    if (nNotRead > 0) {
        std::cerr << "FAILED " << nNotRead << " file(s) of the corpus could not be read" << std::endl;
        return -1;
    }
    return 0;
}
