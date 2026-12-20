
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

#pragma once

#include <string>
#include <fstream>
#include <iostream>

// The directory of the sources of the tests (this file lies in it): the tests find their
// data files through it, so they do not depend on the current directory and on where the
// build directory is
static std::string get_tests_source_dir() {
    std::string sThisFile = __FILE__;
    for (size_t i = 0; i < sThisFile.length(); i++) {
        if (sThisFile[i] == '\\') {
            sThisFile[i] = '/';
        }
    }
    size_t nPos = sThisFile.find_last_of('/');
    return nPos == std::string::npos ? std::string(".") : sThisFile.substr(0, nPos);
}

// sFilePath is relative to src/tests, for example "data/read-file/example.yml"
static std::string find_test_data_file(const std::string &sFilePath) {
    std::string sRet = get_tests_source_dir() + "/" + sFilePath;
    std::ifstream file_(sRet.c_str());
    if (file_) {
        return sRet;
    }
    // the compiler was started with a relative path to the sources: the old way — from the
    // current directory, for a build directory inside the repository
    sRet = "../../src/tests/" + sFilePath;
    for (int i = 0; i < 5; i++) {
        std::ifstream file2_(sRet.c_str());
        if (!file2_) {
            sRet = "../" + sRet;
        } else {
            return sRet;
        }
    }
    std::cerr << "ERROR: Could not find the test data file '" << sFilePath
        << "' (looked in '" << get_tests_source_dir() << "')" << std::endl;
    return "did_not_found_file: " + sFilePath;
}
