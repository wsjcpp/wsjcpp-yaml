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

// The files that work (src/tests/data/fixed): every one is read and written back, and what is
// written back must be the expected text — the file itself, or *.expected.yml next to it when
// the written back form differs from the file. And once more: the written back text is read
// and written back again, it must not change. So a file that began to work stays working: the
// test is red as soon as it does not. A file gets here from the corpus: oracle.py --promote

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <wsjcpp_yaml.h>

#include "helpers.h"
#include "test_fixed_files.h" // made by cmake: the list of the files of fixed

static bool readFile(const std::string &sFilepath, std::string &sContent) {
    std::ifstream file_(sFilepath.c_str(), std::ios::binary);
    if (!file_) {
        return false;
    }
    sContent = std::string(std::istreambuf_iterator<char>(file_), std::istreambuf_iterator<char>());
    return true;
}

int main() {
    std::string sFixedDir = get_tests_source_dir() + "/data/fixed";
    int nCount = 0;
    int nFailed = 0;
    for (int i = 0; FIXED_FILES[i] != NULL; i++) {
        std::string sRelativePath = FIXED_FILES[i];
        nCount++;
        std::string sText;
        if (!readFile(sFixedDir + "/" + sRelativePath, sText)) {
            std::cerr << "FAILED could not read " << sRelativePath << std::endl;
            nFailed++;
            continue;
        }
        // what must be written back: the file, or the expected text next to it
        std::string sExpected = sText;
        std::string sExpectedPath = sFixedDir + "/" + sRelativePath.substr(0, sRelativePath.length() - 4) + ".expected.yml";
        std::string sExpectedText;
        if (readFile(sExpectedPath, sExpectedText)) {
            sExpected = sExpectedText;
        }

        // the library prints to std::cout / std::cerr today: it is kept for the message
        std::ostringstream coutCaptured;
        std::ostringstream cerrCaptured;
        std::streambuf *pOldOut = std::cout.rdbuf(coutCaptured.rdbuf());
        std::streambuf *pOldErr = std::cerr.rdbuf(cerrCaptured.rdbuf());
        std::string sError;
        std::string sWrittenBack;
        std::string sWrittenBackAgain;
        bool bOk = false;
        try {
            wsjcpp::WsjcppYaml yaml;
            bOk = yaml.loadFromString(sRelativePath, sText, sError);
            if (bOk) {
                bOk = yaml.saveToString(sWrittenBack, sError);
            }
            if (bOk) {
                wsjcpp::WsjcppYaml again;
                bOk = again.loadFromString(sRelativePath + " (written back)", sWrittenBack, sError);
                if (bOk) {
                    bOk = again.saveToString(sWrittenBackAgain, sError);
                }
            }
        } catch (const std::exception &e) {
            bOk = false;
            sError = std::string("an exception from the library: ") + e.what();
        }
        std::cout.rdbuf(pOldOut);
        std::cerr.rdbuf(pOldErr);
        std::string sPrinted = coutCaptured.str() + cerrCaptured.str();

        if (!bOk) {
            std::cerr << "FAILED " << sRelativePath << ": " << sError << std::endl << sPrinted;
            nFailed++;
        } else if (sWrittenBack != sExpected) {
            std::cerr << "FAILED " << sRelativePath << ": written back not as the expected text.\n"
                << "----- expected\n" << sExpected << "-----\nwritten back:\n" << sWrittenBack << "-----" << std::endl << sPrinted;
            nFailed++;
        } else if (sWrittenBackAgain != sWrittenBack) {
            std::cerr << "FAILED " << sRelativePath << ": written back once more, the text changed.\n"
                << "----- once\n" << sWrittenBack << "-----\nonce more:\n" << sWrittenBackAgain << "-----" << std::endl;
            nFailed++;
        }
    }
    std::cout << "fixed: " << nCount << " file(s), " << (nCount - nFailed) << " as expected" << std::endl;
    return nFailed == 0 ? 0 : -1;
}
