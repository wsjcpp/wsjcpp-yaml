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

#include "wsjcpp_yaml.h"
#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <sstream>
#if defined(__CODEGEARC__) && !defined(_WIN64)
#include <stdlib.h>
#endif

namespace wsjcpp {

static std::string WSJCPP_INT_TO_STR(int number) {
#if defined(__CODEGEARC__) && !defined(_WIN64)
  // TODO
  char buffer[] = {0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
                   0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0};
#if __CODEGEARC__ == 0x0770
  // 12.2
  _itoa(number, buffer, 10);
#else
  itoa(number, buffer, 10);
#endif
  return std::string(buffer);
#else
  return std::to_string(number);
#endif
}

static std::string WSJCPP_FLOAT_TO_STR(float number) {
  std::string ret;
#if defined(__CODEGEARC__) && !defined(_WIN64)
  // TODO
  char buffer[] = {0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
                   0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0};
#if __CODEGEARC__ == 0x0770
  // 12.2
  _itoa(number, buffer, 10);
#else
  itoa(number, buffer, 10);
#endif
  ret = std::string(buffer);
#else
  ret = std::to_string(number);
#endif
  ret.erase(
    std::find_if(
      ret.rbegin(),
      ret.rend(),
      [](unsigned char ch) {
        return ch != '0';
      }
    ).base(),
    ret.end()
  );
  if (!ret.empty() && ret[ret.length() - 1] == '.') {
    ret += "0"; // '1.' is not a number for a reader of YAML: '1.0' is
  }
  return ret;
}

static std::string WSJCPP_DOUBLE_TO_STR(double number) {
  std::string ret;
#if defined(__CODEGEARC__) && !defined(_WIN64)
  // TODO
  char buffer[] = {0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
                   0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0};
#if __CODEGEARC__ == 0x0770
  // 12.2
  _itoa(number, buffer, 10);
#else
  itoa(number, buffer, 10);
#endif
  ret = std::string(buffer);
#else
  ret = std::to_string(number);
#endif
  ret.erase(
    std::find_if(
      ret.rbegin(),
      ret.rend(),
      [](unsigned char ch) {
        return ch != '0';
      }
    ).base(),
    ret.end()
  );
  if (!ret.empty() && ret[ret.length() - 1] == '.') {
    ret += "0"; // '1.' is not a number for a reader of YAML: '1.0' is
  }
  return ret;
}

namespace {

// true when the string is empty or consists of spaces and tabs only
bool wsjcpp_yaml_onlySpaces(const std::string &sValue) {
  for (size_t i = 0; i < sValue.length(); i++) {
    if (sValue[i] != ' ' && sValue[i] != '\t') {
      return false;
    }
  }
  return true;
}

int wsjcpp_yaml_hexValue(char c) {
  if (c >= '0' && c <= '9') {
    return c - '0';
  }
  if (c >= 'a' && c <= 'f') {
    return c - 'a' + 10;
  }
  if (c >= 'A' && c <= 'F') {
    return c - 'A' + 10;
  }
  return -1;
}

std::string wsjcpp_yaml_hex(unsigned int nValue, int nDigits) {
  char sBuffer[16];
  snprintf(sBuffer, sizeof(sBuffer), "%0*X", nDigits, nValue); // the capital letters, like PyYAML writes
  return std::string(sBuffer);
}

// one utf-8 encoded character for the code point
std::string wsjcpp_yaml_utf8(unsigned int nCodePoint) {
  std::string sRet;
  if (nCodePoint <= 0x7F) {
    sRet += static_cast<char>(nCodePoint);
  } else if (nCodePoint <= 0x7FF) {
    sRet += static_cast<char>(0xC0 | (nCodePoint >> 6));
    sRet += static_cast<char>(0x80 | (nCodePoint & 0x3F));
  } else if (nCodePoint <= 0xFFFF) {
    sRet += static_cast<char>(0xE0 | (nCodePoint >> 12));
    sRet += static_cast<char>(0x80 | ((nCodePoint >> 6) & 0x3F));
    sRet += static_cast<char>(0x80 | (nCodePoint & 0x3F));
  } else if (nCodePoint <= 0x10FFFF) {
    sRet += static_cast<char>(0xF0 | (nCodePoint >> 18));
    sRet += static_cast<char>(0x80 | ((nCodePoint >> 12) & 0x3F));
    sRet += static_cast<char>(0x80 | ((nCodePoint >> 6) & 0x3F));
    sRet += static_cast<char>(0x80 | (nCodePoint & 0x3F));
  }
  return sRet;
}

// nDigits of hex digits at nPos as a code point; nPos is left after them
bool wsjcpp_yaml_readHex(const std::string &sValue, size_t &nPos, int nDigits, unsigned int &nCodePoint) {
  if (nPos + nDigits > sValue.length()) {
    return false;
  }
  unsigned int nValue = 0;
  for (int i = 0; i < nDigits; i++) {
    int nHex = wsjcpp_yaml_hexValue(sValue[nPos + i]);
    if (nHex < 0) {
      return false;
    }
    nValue = (nValue << 4) | static_cast<unsigned int>(nHex);
  }
  nPos += nDigits;
  nCodePoint = nValue;
  return true;
}

// The escape after the backslash of a double quoted scalar, the way the YAML specification
// says (nPos is after the backslash). nPos is left after the escape
bool wsjcpp_yaml_readEscape(const std::string &sValue, size_t &nPos, std::string &sRet, std::string &sError) {
  char c = sValue[nPos];
  nPos++;
  switch (c) {
  case '0':
    sRet += '\0';
    break;
  case 'a':
    sRet += '\a';
    break;
  case 'b':
    sRet += '\b';
    break;
  case 't':
  case '\t':
    sRet += '\t';
    break;
  case 'n':
    sRet += '\n';
    break;
  case 'v':
    sRet += '\v';
    break;
  case 'f':
    sRet += '\f';
    break;
  case 'r':
    sRet += '\r';
    break;
  case 'e':
    sRet += '\x1B';
    break;
  case ' ':
    sRet += ' ';
    break;
  case '"':
    sRet += '"';
    break;
  case '/':
    sRet += '/';
    break;
  case '\\':
    sRet += '\\';
    break;
  case 'N':
    sRet += wsjcpp_yaml_utf8(0x85);
    break; // next line
  case '_':
    sRet += wsjcpp_yaml_utf8(0xA0);
    break; // non-breaking space
  case 'L':
    sRet += wsjcpp_yaml_utf8(0x2028);
    break; // line separator
  case 'P':
    sRet += wsjcpp_yaml_utf8(0x2029);
    break; // paragraph separator
  case 'x':
  case 'u':
  case 'U': {
    int nDigits = c == 'x' ? 2 : (c == 'u' ? 4 : 8);
    unsigned int nCodePoint = 0;
    if (!wsjcpp_yaml_readHex(sValue, nPos, nDigits, nCodePoint)) {
      sError = std::string("'\\") + c + "' is not followed by " + WSJCPP_INT_TO_STR(nDigits) + " hex digits";
      return false;
    }
    // a code point above 0xFFFF may be written as a pair of surrogates
    if (c == 'u' && nCodePoint >= 0xD800 && nCodePoint <= 0xDBFF && nPos + 1 < sValue.length() &&
        sValue[nPos] == '\\' && sValue[nPos + 1] == 'u') {
      size_t nSaved = nPos;
      nPos += 2;
      unsigned int nLow = 0;
      if (wsjcpp_yaml_readHex(sValue, nPos, 4, nLow) && nLow >= 0xDC00 && nLow <= 0xDFFF) {
        nCodePoint = 0x10000 + ((nCodePoint - 0xD800) << 10) + (nLow - 0xDC00);
      } else {
        nPos = nSaved;
      }
    }
    if (nCodePoint > 0x10FFFF) {
      sError = "'\\U" + wsjcpp_yaml_hex(nCodePoint, 8) + "' is above 0x10FFFF";
      return false;
    }
    sRet += wsjcpp_yaml_utf8(nCodePoint);
    break;
  }
  default:
    sError = std::string("unknown escape sequence '\\") + c + "'";
    return false;
  }
  return true;
}

// one character of a double quoted scalar as it has to be written (for escapingString)
void wsjcpp_yaml_escapeChar(unsigned char c, std::string &sRet) {
  switch (c) {
  case '"':
    sRet += "\\\"";
    break;
  case '\\':
    sRet += "\\\\";
    break;
  case '\0':
    sRet += "\\0";
    break;
  case '\a':
    sRet += "\\a";
    break;
  case '\b':
    sRet += "\\b";
    break;
  case '\t':
    sRet += "\\t";
    break;
  case '\n':
    sRet += "\\n";
    break;
  case '\v':
    sRet += "\\v";
    break;
  case '\f':
    sRet += "\\f";
    break;
  case '\r':
    sRet += "\\r";
    break;
  case '\x1B':
    sRet += "\\e";
    break;
  default:
    if (c < 0x20 || c == 0x7F) {
      sRet += "\\x" + wsjcpp_yaml_hex(c, 2);
    } else {
      sRet += static_cast<char>(c);
    }
  }
}

// Can a text be written in a YAML file as it is, so that it is read back as this text? It can
// not when it would be read as something else - a number, null, a boolean (yes, no, on, off and
// the single letters y, n count as booleans in YAML 1.1) - or when it starts with a sign of
// YAML, holds ': ' or ' #', or holds a character that can not be in a plain scalar. Such a text
// made by code is written in double quotes
bool wsjcpp_yaml_needs_quotes(const std::string &sValue) {
  if (sValue.empty()) {
    return true; // nothing is null
  }
  unsigned char c0 = static_cast<unsigned char>(sValue[0]);
  bool bWordStart = std::isalpha(c0) != 0 || c0 == '_' || c0 == '/' || c0 >= 0x80; // a letter, or a path
  if (!bWordStart) {
    // a digit, a sign, a dot (it looks like a number), one of the signs of YAML (- ? : , [ ] { }
    // & * ! | > ' " % @ ` ~ # \), or a space or a tab in front
    return true;
  }
  // the words YAML reads as null or as a boolean, in any case
  std::string sLower = WsjcppYaml::toLower(sValue);
  const char *aWords[] = {"null", "true", "false", "yes", "no", "on", "off", "y", "n"};
  for (unsigned int i = 0; i < sizeof(aWords) / sizeof(aWords[0]); i++) {
    if (sLower == aWords[i]) {
      return true;
    }
  }
  for (size_t i = 0; i < sValue.length(); i++) {
    unsigned char c = static_cast<unsigned char>(sValue[i]);
    if (c < 0x20 || c == 0x7F) {
      return true; // a control character, a line break, a tab
    }
    if (c == '#' && i > 0 && (sValue[i - 1] == ' ' || sValue[i - 1] == '\t')) {
      return true; // a comment would start here
    }
    if (c == ':' && (i + 1 == sValue.length() || sValue[i + 1] == ' ' || sValue[i + 1] == '\t')) {
      return true; // a key would end here
    }
  }
  return sValue[sValue.length() - 1] == ' ';
}

} // namespace

// ---------------------------------------------------------------------
// yaml_place_in_file

yaml_place_in_file::yaml_place_in_file() {
  m_sFilename = "";
  m_nNumberOfLine = 0;
  m_sLine = "";
}

yaml_place_in_file::yaml_place_in_file(const std::string &sFilename, int nNumberOfLine, const std::string &sLine) {
  m_sFilename = sFilename;
  m_nNumberOfLine = nNumberOfLine;
  m_sLine = sLine;
}

std::string yaml_place_in_file::getFilename() const {
  return m_sFilename;
}

void yaml_place_in_file::setFilename(const std::string &sFilename) {
  m_sFilename = sFilename;
}

int yaml_place_in_file::getNumberOfLine() const {
  return m_nNumberOfLine;
}

void yaml_place_in_file::setNumberOfLine(int nNumberOfLine) {
  m_nNumberOfLine = nNumberOfLine;
}

std::string yaml_place_in_file::getLine() const {
  return m_sLine;
}

void yaml_place_in_file::setLine(const std::string &sLine) {
  m_sLine = sLine;
}

std::string yaml_place_in_file::getForLogFormat() {
  return "(" + m_sFilename + ":" + WSJCPP_INT_TO_STR(m_nNumberOfLine + 1) + "): " + m_sLine;
}

// ---------------------------------------------------------------------
// WsjcppYamlNode

#if defined(__CODEGEARC__) && !defined(_WIN64)
#define WSJCPP_NULL NULL
#else
#define WSJCPP_NULL nullptr
#endif

WsjcppYamlNode::WsjcppYamlNode(
  WsjcppYamlNode *pParent, IWsjcppYamlLog *pLog, const yaml_place_in_file &placeInFile, WsjcppYamlNodeType nItemType
) {
  m_pParent = pParent;
  m_pLog = pLog;
  m_placeInFile.setFilename(placeInFile.getFilename());
  m_placeInFile.setLine(placeInFile.getLine());
  m_placeInFile.setNumberOfLine(placeInFile.getNumberOfLine());
  m_nItemType = nItemType;
  m_nValueQuotes = WSJCPP_YAML_QUOTES_NONE;
  m_nNameQuotes = WSJCPP_YAML_QUOTES_NONE;
  m_sSpacesBeforeComment = " ";
  m_b_indent_set = false;
  this->default_indent(); // a node made by code: two spaces deeper than the node it is attached to
  // TODO get child indent

  TAG = "WsjcppYamlNode";
}

WsjcppYamlNode::~WsjcppYamlNode() {
  for (unsigned int i = 0; i < m_vObjects.size(); i++) {
    delete m_vObjects[i];
  }
  m_vObjects.clear();
}

WsjcppYamlNode *WsjcppYamlNode::getParent() {
  return m_pParent;
}

yaml_place_in_file WsjcppYamlNode::getPlaceInFile() {
  return m_placeInFile;
}

void WsjcppYamlNode::setPlaceInFile(const yaml_place_in_file &placeInFile) {
  m_placeInFile.setFilename(placeInFile.getFilename());
  m_placeInFile.setLine(placeInFile.getLine());
  m_placeInFile.setNumberOfLine(placeInFile.getNumberOfLine());
}

void WsjcppYamlNode::set_comment_spacing(const std::string &sSpaces) {
  m_sSpacesBeforeComment = sSpaces;
}

void WsjcppYamlNode::setComment(const std::string &sComment) {
  m_sComment = sComment;
}

std::string WsjcppYamlNode::getComment() {
  return m_sComment;
}

void WsjcppYamlNode::setName(const std::string &sName, wsjcpp::WsjcppYamlQuotes nNameQuotes) {
  if (nNameQuotes == WSJCPP_YAML_QUOTES_NONE && this->made_by_code() && wsjcpp_yaml_needs_quotes(sName)) {
    nNameQuotes = WSJCPP_YAML_QUOTES_DOUBLE; // a name made by code that can not stand as it is
  }
  // an element of a map that is renamed: the index of the map must learn the new name
  if (m_pParent != WSJCPP_NULL && m_pParent->isMap() && m_sName != sName && m_pParent->m_mapIndex.count(m_sName) > 0) {
    m_sName = sName;
    m_nNameQuotes = nNameQuotes;
    m_pParent->rebuildIndex();
    return;
  }
  m_sName = sName;
  if (m_sName.find('\n') != std::string::npos) {
    // automaticly set quotes double for escaping
    nNameQuotes = WSJCPP_YAML_QUOTES_DOUBLE;
  }
  m_nNameQuotes = nNameQuotes;
}

std::string WsjcppYamlNode::getName() {
  return m_sName;
}

WsjcppYamlQuotes WsjcppYamlNode::getNameQuotes() {
  return m_nNameQuotes;
}

bool WsjcppYamlNode::isEmpty() {
  return m_nItemType == WSJCPP_YAML_NODE_EMPTY;
}

void WsjcppYamlNode::doEmpty() {
  if (m_nItemType == WSJCPP_YAML_NODE_UNDEFINED) {
    m_nItemType = WSJCPP_YAML_NODE_EMPTY;
  } else {
    throw std::runtime_error(TAG + ": Element already defined as '" + this->getNodeTypeAsString() + "'");
  }
}

bool WsjcppYamlNode::isUndefined() {
  return m_nItemType == WSJCPP_YAML_NODE_UNDEFINED;
}

void WsjcppYamlNode::doArray() {
  if (m_nItemType == WSJCPP_YAML_NODE_UNDEFINED) {
    m_nItemType = WSJCPP_YAML_NODE_ARRAY;
  } else {
    throw std::runtime_error(TAG + ": Element already defined as '" + this->getNodeTypeAsString() + "'");
  }
}

void WsjcppYamlNode::doMap() {
  if (m_nItemType == WSJCPP_YAML_NODE_UNDEFINED) {
    m_nItemType = WSJCPP_YAML_NODE_MAP;
  } else {
    throw std::runtime_error(TAG + ": Element already defined as '" + this->getNodeTypeAsString() + "'");
  }
}

void WsjcppYamlNode::doValue() {
  if (m_nItemType == WSJCPP_YAML_NODE_UNDEFINED) {
    m_nItemType = WSJCPP_YAML_NODE_VALUE;
  } else {
    throw std::runtime_error(TAG + ": Element already defined as '" + this->getNodeTypeAsString() + "'");
  }
}

bool WsjcppYamlNode::isMap() {
  return m_nItemType == WSJCPP_YAML_NODE_MAP;
}

bool WsjcppYamlNode::hasElement(const std::string &sName) {
  if (m_nItemType != WSJCPP_YAML_NODE_MAP) {
    throw std::runtime_error(TAG + ": hasElement('" + sName + "'): Element must be map");
  }
  return m_mapIndex.find(sName) != m_mapIndex.end();
}

WsjcppYamlNode *WsjcppYamlNode::getElement(const std::string &sName) {
  if (m_nItemType != WSJCPP_YAML_NODE_MAP) {
    throw std::runtime_error(TAG + ": getElement (" + sName + "): Element must be map " + this->getForLogFormat());
  }
  std::unordered_map<std::string, size_t>::iterator it = m_mapIndex.find(sName);
  if (it == m_mapIndex.end()) {
    throw_error(TAG + "Element '" + sName + "' not found for " + this->getForLogFormat());
    return WSJCPP_NULL;
  }
  return m_vObjects[it->second];
}

WsjcppYamlNode *WsjcppYamlNode::find_element(const std::string &sName) {
  if (m_nItemType != WSJCPP_YAML_NODE_MAP) {
    return WSJCPP_NULL;
  }
  std::unordered_map<std::string, size_t>::iterator it = m_mapIndex.find(sName);
  return it == m_mapIndex.end() ? WSJCPP_NULL : m_vObjects[it->second];
}

void WsjcppYamlNode::rebuildIndex() {
  m_mapIndex.clear();
  for (size_t i = 0; i < m_vObjects.size(); i++) {
    if (!m_vObjects[i]->isEmpty()) {
      m_mapIndex[m_vObjects[i]->getName()] = i;
    }
  }
}

bool WsjcppYamlNode::is_null() {
  if (m_nItemType == WSJCPP_YAML_NODE_UNDEFINED) {
    return true;
  }
  if (m_nItemType != WSJCPP_YAML_NODE_VALUE || m_nValueQuotes != WSJCPP_YAML_QUOTES_NONE) {
    return false;
  }
  // null is written as null, Null or NULL (and as ~)
  return m_sValue.empty() || m_sValue == "~" || m_sValue == "null" || m_sValue == "Null" || m_sValue == "NULL";
}

bool WsjcppYamlNode::is_int64() {
  long long nValue = 0;
  return this->val_int64(nValue);
}

bool WsjcppYamlNode::val_int64(long long &nValue) {
  nValue = 0;
  if (m_nItemType != WSJCPP_YAML_NODE_VALUE || m_nValueQuotes != WSJCPP_YAML_QUOTES_NONE || m_sValue.empty()) {
    return false;
  }
  size_t n = (m_sValue[0] == '-' || m_sValue[0] == '+') ? 1 : 0;
  if (n >= m_sValue.length()) {
    return false; // the sign alone
  }
  for (size_t i = n; i < m_sValue.length(); i++) {
    if (m_sValue[i] < '0' || m_sValue[i] > '9') {
      return false;
    }
  }
  errno = 0;
  char *pEnd = WSJCPP_NULL;
  long long nParsed = std::strtoll(m_sValue.c_str(), &pEnd, 10);
  if (errno != 0 || pEnd == WSJCPP_NULL || *pEnd != '\0') {
    return false; // too big for a long long
  }
  nValue = nParsed;
  return true;
}

std::vector<WsjcppYamlNode *> WsjcppYamlNode::get_elements() {
  std::vector<WsjcppYamlNode *> vRet;
  for (size_t i = 0; i < m_vObjects.size(); i++) {
    if (!m_vObjects[i]->isEmpty()) {
      vRet.push_back(m_vObjects[i]);
    }
  }
  return vRet;
}

WsjcppYamlNode *WsjcppYamlNode::clone(WsjcppYamlNode *pParent) {
  yaml_place_in_file pl;
  WsjcppYamlNode *pCopy = new WsjcppYamlNode(pParent, m_pLog, pl, m_nItemType);
  pCopy->setPlaceInFile(m_placeInFile);
  pCopy->m_sName = m_sName;
  pCopy->m_nNameQuotes = m_nNameQuotes;
  pCopy->m_sValue = m_sValue;
  pCopy->m_nValueQuotes = m_nValueQuotes;
  pCopy->m_sComment = m_sComment;
  pCopy->m_sSpacesBeforeComment = m_sSpacesBeforeComment;
  pCopy->m_nNodeDiffIndent = m_nNodeDiffIndent;
  pCopy->m_sNodeDiffIndent = m_sNodeDiffIndent;
  pCopy->m_nNodeIndent = m_nNodeIndent;
  pCopy->m_b_indent_set = m_b_indent_set;
  for (size_t i = 0; i < m_vObjects.size(); i++) {
    pCopy->m_vObjects.push_back(m_vObjects[i]->clone(pCopy));
  }
  pCopy->rebuildIndex();
  return pCopy;
}

bool WsjcppYamlNode::setElement(const std::string &sName, WsjcppYamlNode *pItem) {
  if (m_nItemType == WSJCPP_YAML_NODE_UNDEFINED) {
    m_nItemType = WSJCPP_YAML_NODE_MAP; // change item type to map on first element
  }

  if (m_nItemType != WSJCPP_YAML_NODE_MAP) {
    throw std::runtime_error(
      TAG + ": setElement, Element must be 'map' for " + pItem->getPlaceInFile().getForLogFormat()
    );
  }

  // the element gets its name, when it has none (the quotes it was given are kept)
  if (pItem->getName() != sName) {
    pItem->setName(sName, pItem->getNameQuotes());
  }
  pItem->m_pParent = this; // the map owns it from now on
  if (!pItem->m_b_indent_set) {
    pItem->default_indent();
  }

  std::unordered_map<std::string, size_t>::iterator it = m_mapIndex.find(sName);
  if (it != m_mapIndex.end()) {
    // the map has an element under this name: it is replaced, on its place (the lines that
    // hold nothing stay where they are)
    delete m_vObjects[it->second];
    m_vObjects[it->second] = pItem;
    return true;
  }
  // The empty line that was here before (issue 30: a new element went after it) is placed
  // right by the parser now: an empty line belongs to the element the next line of the file
  // belongs to, not to the inside of the block before it. So a new element simply goes
  // to the end, and an empty line inside a map stays where it is
  m_mapIndex[sName] = m_vObjects.size();
  m_vObjects.push_back(pItem);
  return true;
}

void WsjcppYamlNode::default_indent() {
  // two spaces deeper than the node it is attached to; a node of the root of the document (the
  // root has no parent of its own) stands on the first column
  m_nNodeDiffIndent = (m_pParent != WSJCPP_NULL && m_pParent->getParent() != WSJCPP_NULL) ? 2 : 0;
  m_sNodeDiffIndent = m_nNodeDiffIndent == 2 ? "  " : "";
  m_nNodeIndent = (m_pParent != WSJCPP_NULL ? m_pParent->getNodeIndent() : 0) + m_nNodeDiffIndent;
  // the nodes made by code inside this one follow it: a map made by hand and attached to the
  // document gets its indent here, and its elements too
  for (size_t i = 0; i < m_vObjects.size(); i++) {
    if (!m_vObjects[i]->m_b_indent_set) {
      m_vObjects[i]->default_indent();
    }
  }
}

bool WsjcppYamlNode::removeElement(const std::string &sName) {
  if (m_nItemType != WSJCPP_YAML_NODE_MAP) {
    throw std::runtime_error(TAG + ": removeElement: Element must be map");
  }
  std::unordered_map<std::string, size_t>::iterator itIndex = m_mapIndex.find(sName);
  if (itIndex == m_mapIndex.end()) {
    return false;
  }
  WsjcppYamlNode *pItem = m_vObjects[itIndex->second];
  m_vObjects.erase(m_vObjects.begin() + static_cast<std::ptrdiff_t>(itIndex->second));
  delete pItem;
  rebuildIndex(); // the places of the elements after it moved
  return true;
}

std::vector<std::string> WsjcppYamlNode::getKeys() {
  if (m_nItemType != WSJCPP_YAML_NODE_MAP) {
    throw std::runtime_error(TAG + ": getKeys: Element must be map");
  }
  std::vector<std::string> vKeys;
  for (unsigned int i = 0; i < m_vObjects.size(); i++) {
    WsjcppYamlNode *pItem = m_vObjects[i];
    if (pItem->isValue() || pItem->isMap() || pItem->isArray() || pItem->isUndefined()) {
      std::string sName = pItem->getName();
      vKeys.push_back(sName);
    }
  }
  return vKeys;
}

bool WsjcppYamlNode::setElementValue(
  const std::string &sName,
  const std::string &sValue,
  wsjcpp::WsjcppYamlQuotes nNameQuotes,
  wsjcpp::WsjcppYamlQuotes nValueQuotes
) {
  if (m_nItemType == WSJCPP_YAML_NODE_UNDEFINED) {
    m_nItemType = WSJCPP_YAML_NODE_MAP; // change item type to map on first element
  }

  if (m_nItemType != WSJCPP_YAML_NODE_MAP) {
    throw std::runtime_error(
      TAG + ": setElement, Element must be 'map' for " + this->getPlaceInFile().getForLogFormat()
    );
  }

  if (this->hasElement(sName)) {
    WsjcppYamlNode *pItem = this->getElement(sName);
    pItem->setValue(sValue, nValueQuotes);
  } else {
    yaml_place_in_file pl;
    WsjcppYamlNode *pNewItem = new WsjcppYamlNode(this, m_pLog, pl, WSJCPP_YAML_NODE_VALUE);
    pNewItem->setName(sName, nNameQuotes);
    pNewItem->setValue(sValue, nValueQuotes);
    this->setElement(sName, pNewItem);
  }
  return true;
}

bool WsjcppYamlNode::createElementMap(const std::string &sName, wsjcpp::WsjcppYamlQuotes nNameQuotes) {
  if (m_nItemType != WSJCPP_YAML_NODE_MAP) {
    throw std::runtime_error(
      TAG + ": createElementMap, Element must be 'map' for " + this->getPlaceInFile().getForLogFormat()
    );
  }
  if (this->hasElement(sName)) {
    return false; // already exists
  }
  yaml_place_in_file pl;
  WsjcppYamlNode *pNewItem = new WsjcppYamlNode(this, m_pLog, pl, WSJCPP_YAML_NODE_MAP);
  pNewItem->setName(sName, nNameQuotes);
  // pNewItem->setNodeIndents({2});
  this->setElement(sName, pNewItem);
  return true;
}

WsjcppYamlNode *WsjcppYamlNode::createElementMap() {
  if (m_nItemType != WSJCPP_YAML_NODE_ARRAY) {
    throw std::runtime_error(
      TAG + ": createElementMap, Element must be 'array' for " + this->getPlaceInFile().getForLogFormat()
    );
  }
  yaml_place_in_file pl;
  WsjcppYamlNode *pNewItem = new WsjcppYamlNode(this, m_pLog, pl, WSJCPP_YAML_NODE_MAP);
  this->appendElement(pNewItem);
  return pNewItem;
}

bool WsjcppYamlNode::createElementArray(const std::string &sName, wsjcpp::WsjcppYamlQuotes nNameQuotes) {
  if (m_nItemType != WSJCPP_YAML_NODE_MAP) {
    throw std::runtime_error(
      TAG + ": createElementArray, Element must be 'map' for " + this->getPlaceInFile().getForLogFormat()
    );
  }
  if (this->hasElement(sName)) {
    return false;
  }
  yaml_place_in_file pl;
  WsjcppYamlNode *pNewItem = new WsjcppYamlNode(this, m_pLog, pl, WSJCPP_YAML_NODE_ARRAY);
  pNewItem->setName(sName, nNameQuotes);
  this->setElement(sName, pNewItem);
  return true;
}

bool WsjcppYamlNode::isArray() {
  return m_nItemType == WSJCPP_YAML_NODE_ARRAY;
}

int WsjcppYamlNode::getLength() {
  if (m_nItemType != WSJCPP_YAML_NODE_ARRAY) {
    throw std::runtime_error(TAG + ": getLength, Element must be array for " + this->getForLogFormat());
  }
  int nCount = 0;
  for (unsigned int i = 0; i < m_vObjects.size(); i++) {
    if (!m_vObjects[i]->isEmpty()) {
      nCount++;
    }
  }
  return nCount;
}

WsjcppYamlNode *WsjcppYamlNode::getElement(int i) {
  if (m_nItemType != WSJCPP_YAML_NODE_ARRAY) {
    throw std::runtime_error(TAG + ": getElement, Element must be array");
  }
  int nCounter = -1;
  WsjcppYamlNode *pItem = WSJCPP_NULL;
  for (unsigned int n = 0; n < m_vObjects.size(); n++) {
    if (!m_vObjects[n]->isEmpty()) {
      nCounter++;
      if (nCounter == i) {
        pItem = m_vObjects[n];
        break;
      }
    }
  }
  if (pItem == WSJCPP_NULL) {
    throw std::runtime_error(
      TAG + ": getElement(" + WSJCPP_INT_TO_STR(i) + "), Out of range in array for '" +
      this->getPlaceInFile().getLine() + "'"
    );
  }
  return pItem;
}

bool WsjcppYamlNode::appendElement(WsjcppYamlNode *pNode) {
  if (pNode->isEmpty()) {
    m_vObjects.push_back(pNode); // TODO clone object
    return true;
  }
  if (m_nItemType != WSJCPP_YAML_NODE_ARRAY) {
    throw std::runtime_error(
      TAG +
      ": appendElement, "
      "tring add node \n"
      "    name='" +
      pNode->getName() +
      "'\n"
      "    type=" +
      pNode->getNodeTypeAsString() +
      "\n"
      "    line=" +
      WSJCPP_INT_TO_STR(pNode->getNumberOfLine()) +
      ")\n"
      " To element (must be array) \n" +
      this->getForLogFormat()
    );
  }
  pNode->m_pParent = this; // the array owns it from now on
  if (!pNode->m_b_indent_set) {
    pNode->default_indent();
  }
  m_vObjects.push_back(pNode); // TODO clone object
  return true;
}

bool WsjcppYamlNode::appendElementValue(const std::string &sValue, wsjcpp::WsjcppYamlQuotes nValueQuotes) {
  if (m_nItemType != WSJCPP_YAML_NODE_ARRAY) {
    throw std::runtime_error(TAG + ": appendElementValue, Element must be array for " + this->getForLogFormat());
  }
  yaml_place_in_file pl;
  WsjcppYamlNode *pNewItem = new WsjcppYamlNode(this, m_pLog, pl, WSJCPP_YAML_NODE_VALUE);
  pNewItem->setValue(sValue, nValueQuotes);
  return this->appendElement(pNewItem);
}

WsjcppYamlNode *WsjcppYamlNode::append_element_map() {
  if (m_nItemType != WSJCPP_YAML_NODE_ARRAY) {
    throw std::runtime_error(TAG + ": append_element_map, Element must be array for " + this->getForLogFormat());
  }
  yaml_place_in_file pl;
  WsjcppYamlNode *pNewItem = new WsjcppYamlNode(this, m_pLog, pl, WSJCPP_YAML_NODE_MAP);
  this->appendElement(pNewItem);
  return pNewItem;
}

WsjcppYamlNode *WsjcppYamlNode::append_element_array() {
  if (m_nItemType != WSJCPP_YAML_NODE_ARRAY) {
    throw std::runtime_error(TAG + ": append_element_array, Element must be array for " + this->getForLogFormat());
  }
  yaml_place_in_file pl;
  WsjcppYamlNode *pNewItem = new WsjcppYamlNode(this, m_pLog, pl, WSJCPP_YAML_NODE_ARRAY);
  this->appendElement(pNewItem);
  return pNewItem;
}

bool WsjcppYamlNode::removeElement(int i) {
  if (m_nItemType != WSJCPP_YAML_NODE_ARRAY) {
    throw std::runtime_error(TAG + ": removeElement, Element must be array for " + this->getForLogFormat());
  }
  int nCounter = -1;
  WsjcppYamlNode *pItem = WSJCPP_NULL;
  for (unsigned int n = 0; n < m_vObjects.size(); n++) {
    if (!m_vObjects[n]->isEmpty()) {
      nCounter++;
      if (nCounter == i) {
        pItem = m_vObjects[n];
        break;
      }
    }
  }
  if (pItem == WSJCPP_NULL) {
    throw std::runtime_error(
      TAG + ": removeElement(" + WSJCPP_INT_TO_STR(i) + "), Out of range in array for '" +
      this->getPlaceInFile().getLine() + "'"
    );
  }
  std::vector<WsjcppYamlNode *>::iterator it;
  for (it = m_vObjects.begin(); it != m_vObjects.end(); ++it) {
    if (*it == pItem) {
      delete pItem;
      m_vObjects.erase(it);
      return true;
    }
  }
  return false;
}

bool WsjcppYamlNode::isValue() {
  return m_nItemType == WSJCPP_YAML_NODE_VALUE;
}

std::string WsjcppYamlNode::getValue() {
  if (m_nItemType != WSJCPP_YAML_NODE_VALUE) {
    throw std::runtime_error(TAG + ": getValue, Element must be value for " + this->getForLogFormat());
  }
  return m_sValue;
}

void WsjcppYamlNode::setValue(const std::string &sValue, wsjcpp::WsjcppYamlQuotes nQuotes) {
  if (m_nItemType != WSJCPP_YAML_NODE_VALUE) {
    throw std::runtime_error(TAG + ": setValue, Element must be value for " + this->getForLogFormat());
  }
  if (nQuotes == WSJCPP_YAML_QUOTES_NONE && wsjcpp_yaml_needs_quotes(sValue)) {
    // a value made by code that would be read as something else - a number, null, a boolean -
    // or that can not be written as it is (a line break in it, a sign of YAML in front):
    // double quotes
    nQuotes = WSJCPP_YAML_QUOTES_DOUBLE;
  }
  m_nValueQuotes = nQuotes;
  m_sValue = sValue;
}

void WsjcppYamlNode::set_value_with_quotes(const std::string &sValue, wsjcpp::WsjcppYamlQuotes nQuotes) {
  if (m_nItemType != WSJCPP_YAML_NODE_VALUE) {
    throw std::runtime_error(TAG + ": set_value_with_quotes, Element must be value for " + this->getForLogFormat());
  }
  if (nQuotes == WSJCPP_YAML_QUOTES_NONE && sValue.find('\n') != std::string::npos) {
    // a plain scalar can not hold a line break: a plain scalar read over several lines of the
    // file with an empty line in it is written in double quotes
    nQuotes = WSJCPP_YAML_QUOTES_DOUBLE;
  }
  m_nValueQuotes = nQuotes;
  m_sValue = sValue;
}

WsjcppYamlQuotes WsjcppYamlNode::getValueQuotes() {
  return m_nValueQuotes;
}

std::string WsjcppYamlNode::getSerializedName() {
  std::string sRet = "";
  if (this->getNameQuotes() == WSJCPP_YAML_QUOTES_DOUBLE) {
    sRet += "\"" + escapingString(this->getName()) + "\"";
  } else if (this->getNameQuotes() == WSJCPP_YAML_QUOTES_SINGLE) {
    sRet += singleQuotedString(this->getName());
  } else {
    sRet += this->getName();
  }
  return sRet;
}

std::string WsjcppYamlNode::toString(std::string sIndent) {
  std::string sRet = "";
  if (this->isValue()) {
    if (m_nValueQuotes == WSJCPP_YAML_QUOTES_DOUBLE) {
      sRet = "\"" + escapingString(m_sValue) + "\"";
    } else if (m_nValueQuotes == WSJCPP_YAML_QUOTES_SINGLE) {
      sRet = singleQuotedString(m_sValue);
    } else {
      sRet = m_sValue;
    }
    if (m_sComment.length() > 0) {
      if (sRet.length() > 0) {
        sRet += m_sSpacesBeforeComment;
      }
      sRet += "# " + m_sComment;
    }
  } else if (this->isUndefined()) {
    for (unsigned int i = 0; i < m_vObjects.size(); i++) {
      if (m_vObjects[i]->isEmpty()) {
        sRet += "\n";
      } else {
        if (m_pLog != WSJCPP_NULL) {
          m_pLog->warn(TAG, "Undefined element contains something else");
        }
      }
      // sRet += std::to_string(m_vObjects.size());
    }
    return sRet;
  } else if (this->isEmpty()) {
    if (m_sComment.length() > 0) {
      sRet += sIndent + m_sNodeDiffIndent + "# " + m_sComment;
    }
    return sRet;
  } else if (this->isArray()) {
    for (unsigned int i = 0; i < m_vObjects.size(); i++) {
      WsjcppYamlNode *pNode = m_vObjects[i];
      if (pNode->isEmpty()) {
        // std::string sVal = pNode->toString(sIndent + pNode->getStringNodeLastIndent());
        std::string sVal = pNode->toString(sIndent);
        sRet += sVal;
      } else if (pNode->isMap()) {
        sRet += sIndent + pNode->getStringNodeLastIndent();
        if (pNode->getKeys().empty()) {
          sRet += "- {}"; // an empty mapping
        } else {
          std::string s = pNode->toString(sIndent + pNode->getStringNodeLastIndent());
          WsjcppYaml::ltrim(s);
          sRet += "- " + s;
        }
      } else if (pNode->isArray()) {
        // an array inside the array ('- - 1'): its first item stands after the '-' of
        // the item, the rest on the lines after it, on the column of the first one
        sRet += sIndent + pNode->getStringNodeLastIndent();
        if (pNode->getLength() == 0) {
          sRet += "- []"; // an empty array
        } else {
          std::string s = pNode->toString(sIndent + pNode->getStringNodeLastIndent());
          WsjcppYaml::ltrim(s);
          sRet += "- " + s;
        }
      } else {
        sRet += sIndent + pNode->getStringNodeLastIndent();
        sRet += "- " + pNode->toString();
      }
      sRet += "\n";
    }
    removeLastCharNewLine(sRet);
  } else if (this->isMap()) {
    if (m_vObjects.size() > 0) {
      // sRet += "-s-" + std::to_string(m_vObjects.size()) + "--";
      for (unsigned int i = 0; i < m_vObjects.size(); i++) {
        WsjcppYamlNode *pNode = m_vObjects[i];
        if (pNode->isEmpty()) {
          std::string s = pNode->toString(sIndent);
          // WsjcppLog::warn(TAG, "Empty");
          // WsjcppYaml::trim(s);
          // sRet += s + " # rmpty";
          sRet += s;
        } else if (pNode->isUndefined()) {
          std::string s = pNode->toString();
          sRet += sIndent + pNode->getStringNodeLastIndent() + pNode->getSerializedName() + ":";
          if (pNode->hasObjects()) {
            sRet += "\n" + pNode->toString();
            removeLastCharNewLine(sRet);
          }
        } else if (pNode->isArray() || pNode->isMap()) {
          sRet += sIndent + pNode->getStringNodeLastIndent() + pNode->getSerializedName() + ":";
          if (pNode->getComment().length() > 0) {
            sRet += pNode->comment_spacing() + "# " + pNode->getComment();
          }
          std::string s = pNode->toString(sIndent + pNode->getStringNodeLastIndent());
          if (pNode->isMap()) {
            sRet += pNode->getKeys().empty() ? " {}" : "\n"; // an empty mapping is {}
          }
          if (pNode->isArray()) {
            sRet += pNode->getLength() == 0 ? " []" : "\n"; // an empty array is []
          }
          sRet += s;
        } else {
          std::string sVal = pNode->toString();
          std::string sVal_ = sVal;
          sVal_ = WsjcppYaml::trim(sVal_);
          if (sVal_.length() > 0) {
            sVal = " " + sVal;
          }
          WsjcppYaml::rtrim(sVal);
          sRet += sIndent + pNode->getStringNodeLastIndent() + pNode->getSerializedName() + ":" + sVal;
        }
        sRet += "\n";
      }
      removeLastCharNewLine(sRet);
    }
  } else {
    if (m_pLog != WSJCPP_NULL) {
      m_pLog->warn(TAG, "a node of a type the writer does not know");
    }
    sRet = ""; // undefined element must be empty
  }

  if (m_pParent == WSJCPP_NULL) {
    removeLastCharNewLine(sRet);
  }
  return sRet;
}

std::string WsjcppYamlNode::getNodeTypeAsString() {
  if (m_nItemType == WSJCPP_YAML_NODE_UNDEFINED) {
    return "undefined";
  } else if (m_nItemType == WSJCPP_YAML_NODE_ARRAY) {
    return "array";
  } else if (m_nItemType == WSJCPP_YAML_NODE_MAP) {
    return "map";
  } else if (m_nItemType == WSJCPP_YAML_NODE_VALUE) {
    return "value";
  }
  return "unknown";
}

std::string WsjcppYamlNode::getForLogFormat() {
  return m_placeInFile.getForLogFormat();
}

int WsjcppYamlNode::getNodeLastIndent() {
  return m_nNodeDiffIndent;
}

std::string WsjcppYamlNode::getStringNodeLastIndent() {
  return m_sNodeDiffIndent;
}

void WsjcppYamlNode::setNodeIndents(const std::vector<int> &vNodeIndents) {
  m_b_indent_set = true;
  m_nNodeDiffIndent = vNodeIndents.back();
  m_sNodeDiffIndent = "";
  for (int i = 0; i < m_nNodeDiffIndent; i++) {
    m_sNodeDiffIndent += " ";
  }
  m_nNodeIndent = 0;
  for (unsigned int i = 0; i < vNodeIndents.size(); i++) {
    m_nNodeIndent += vNodeIndents[i];
  }
}

int WsjcppYamlNode::getNodeIndent() {
  return m_nNodeIndent;
}

int WsjcppYamlNode::getNumberOfLine() const {
  return m_placeInFile.getNumberOfLine();
}

void WsjcppYamlNode::setNumberOfLine(int nNumberOfLine) {
  m_placeInFile.setNumberOfLine(nNumberOfLine);
}

void WsjcppYamlNode::throw_error(const std::string &sError) {
  throw std::runtime_error(sError.c_str());
}

void WsjcppYamlNode::removeLastCharNewLine(std::string &sLine) {
  size_t nLen = sLine.length();
  if (nLen > 0 && sLine[nLen - 1] == '\n') {
    sLine = sLine.substr(0, nLen - 1);
  }
}

// The value for a double quoted scalar: every character that can not stand there as it is
// is escaped — the quote, the backslash and the control characters, the way the YAML
// specification says, and the characters YAML counts as a line or a special space
std::string WsjcppYamlNode::escapingString(const std::string &sVal) {
  std::string sRet;
  for (size_t i = 0; i < sVal.length(); i++) {
    unsigned char c = static_cast<unsigned char>(sVal[i]);
    if (c == 0xC2 && i + 1 < sVal.length()) {
      // U+0085 (next line) and U+00A0 (non-breaking space) in utf-8
      unsigned char c2 = static_cast<unsigned char>(sVal[i + 1]);
      if (c2 == 0x85) {
        sRet += "\\N";
        i++;
        continue;
      }
      if (c2 == 0xA0) {
        sRet += "\\_";
        i++;
        continue;
      }
    }
    if (c == 0xE2 && i + 2 < sVal.length() && static_cast<unsigned char>(sVal[i + 1]) == 0x80) {
      // U+2028 (line separator) and U+2029 (paragraph separator) in utf-8
      unsigned char c3 = static_cast<unsigned char>(sVal[i + 2]);
      if (c3 == 0xA8) {
        sRet += "\\L";
        i += 2;
        continue;
      }
      if (c3 == 0xA9) {
        sRet += "\\P";
        i += 2;
        continue;
      }
    }
    wsjcpp_yaml_escapeChar(c, sRet);
  }
  return sRet;
}

// The value for a single quoted scalar: a quote is written twice, nothing else is escaped
std::string WsjcppYamlNode::singleQuotedString(const std::string &sVal) {
  std::string sRet = "'";
  for (size_t i = 0; i < sVal.length(); i++) {
    if (sVal[i] == '\'') {
      sRet += '\'';
    }
    sRet += sVal[i];
  }
  sRet += '\'';
  return sRet;
}

bool WsjcppYamlNode::hasContent(const std::string &sVal) {
  std::string sVal_ = sVal;
  sVal_ = WsjcppYaml::trim(sVal_);
  return sVal_.length() > 0;
}

bool WsjcppYamlNode::hasObjects() {
  return m_vObjects.size() > 0;
}

// ---------------------------------------------------------------------
// WsjcppYamlParsebleLine

WsjcppYamlParsebleLine::WsjcppYamlParsebleLine(int nLine) {
  initInstance(nLine);
}

WsjcppYamlParsebleLine::WsjcppYamlParsebleLine() {
  initInstance(-1);
}

void WsjcppYamlParsebleLine::initInstance(int nLine) {
  TAG = "WsjcppYamlParsebleLine(line:" + WSJCPP_INT_TO_STR(nLine) + ")";
  m_nLineNumber = nLine;
  m_sPrefix = "";
  m_bArrayItem = false;
  m_sComment = "";
  m_sTagName = "";
  m_sValue = "";
  m_nNameQuotes = WSJCPP_YAML_QUOTES_NONE;
  m_nValueQuotes = WSJCPP_YAML_QUOTES_NONE;
  m_bHasComment = false;
  m_bEmptyLine = false;
}

int WsjcppYamlParsebleLine::getLineNumber() {
  return m_nLineNumber;
}

std::string WsjcppYamlParsebleLine::getPrefix() {
  return m_sPrefix;
}

int WsjcppYamlParsebleLine::getIndent() {
  return int(m_sPrefix.length());
}

bool WsjcppYamlParsebleLine::isArrayItem() {
  return m_bArrayItem;
}

std::string WsjcppYamlParsebleLine::getComment() {
  return m_sComment;
}

bool WsjcppYamlParsebleLine::hasComment() {
  return m_bHasComment;
}

std::string WsjcppYamlParsebleLine::getName() {
  return m_sTagName;
}

WsjcppYamlQuotes WsjcppYamlParsebleLine::getNameQuotes() {
  return m_nNameQuotes;
}

bool WsjcppYamlParsebleLine::isEmptyName() {
  return m_sTagName.length() == 0;
}

std::string WsjcppYamlParsebleLine::getValue() {
  return m_sValue;
}

WsjcppYamlQuotes WsjcppYamlParsebleLine::getValueQuotes() {
  return m_nValueQuotes;
}

bool WsjcppYamlParsebleLine::isEmptyValue() {
  return m_sValue.length() == 0;
}

bool WsjcppYamlParsebleLine::isEmptyLine() {
  return m_bEmptyLine;
}

enum WsjcppYamlParserLineStates {
  WSJCPP_YAML_PARSER_LINE_STATE_NO,
  WSJCPP_YAML_PARSER_LINE_STATE_VALUE,
  WSJCPP_YAML_PARSER_LINE_STATE_COMMENT,
  WSJCPP_YAML_PARSER_LINE_STATE_STRING_DOUBLE_QUOTES,
  WSJCPP_YAML_PARSER_LINE_STATE_STRING_SINGLE_QUOTES,
  WSJCPP_YAML_PARSER_LINE_STATE_ESCAPING_DOUBLE_QUOTES,
  WSJCPP_YAML_PARSER_LINE_STATE_ESCAPING_SINGLE_QUOTES
};

bool WsjcppYamlParsebleLine::parseLine(const std::string &sLine, std::string &sError) {
  // reset variables
  m_bArrayItem = false;
  m_sPrefix = "";
  m_sComment = "";
  m_sTagName = "";
  m_sValue = "";
  m_bHasComment = false;
  m_nNameQuotes = WSJCPP_YAML_QUOTES_NONE;
  m_nValueQuotes = WSJCPP_YAML_QUOTES_NONE;
  m_bEmptyLine = false;
  std::string sLineTrim = sLine;
  sLineTrim = WsjcppYaml::trim(sLineTrim);
  if (sLineTrim.length() == 0) {
    m_bEmptyLine = true;
    return true;
  }

  WsjcppYamlParserLineStates state = WSJCPP_YAML_PARSER_LINE_STATE_NO;
  char cPrev = ' ';
  bool bQuotedClosed = false; // a quoted scalar of the line is over: only ' ', ':' or a comment may follow
  for (unsigned int i = 0; i < sLine.length(); i++) {
    char c = sLine[i];
    if (bQuotedClosed && state == WSJCPP_YAML_PARSER_LINE_STATE_VALUE && c != ' ' && c != '\t' && c != ':' &&
        c != '#') {
      sError = "Line has wrong format: a text after a quoted string (line: " + sLine + ")";
      return false;
    }
    if ((c == ' ' || c == '\t') && state == WSJCPP_YAML_PARSER_LINE_STATE_NO) {
      m_sPrefix += c;
    } else if (c == '#' && (state == WSJCPP_YAML_PARSER_LINE_STATE_NO ||
                            (state == WSJCPP_YAML_PARSER_LINE_STATE_VALUE && (cPrev == ' ' || cPrev == '\t')))) {
      // a comment starts with '#' at the beginning of the line or after a space;
      // 'abc#def' is a value with the '#' in it
      state = WSJCPP_YAML_PARSER_LINE_STATE_COMMENT;
      m_bHasComment = true;
    } else if (state == WSJCPP_YAML_PARSER_LINE_STATE_COMMENT) {
      if (c != '\r') {
        m_sComment += c;
      }
    } else if (c == '-' && state == WSJCPP_YAML_PARSER_LINE_STATE_NO) {
      m_bArrayItem = true;
      state = WSJCPP_YAML_PARSER_LINE_STATE_VALUE;
    } else if ((c != ' ' && c != '\t') && state == WSJCPP_YAML_PARSER_LINE_STATE_NO) {
      state = WSJCPP_YAML_PARSER_LINE_STATE_VALUE;
      m_sValue += c;
      if (c == '"') {
        state = WSJCPP_YAML_PARSER_LINE_STATE_STRING_DOUBLE_QUOTES;
      }
      if (c == '\'') {
        state = WSJCPP_YAML_PARSER_LINE_STATE_STRING_SINGLE_QUOTES;
      }
    } else if (c == '"' && state == WSJCPP_YAML_PARSER_LINE_STATE_VALUE) {
      // a quote opens a quoted string only where the value starts; inside a plain value
      // it is a character of it ('echo "hello"', "it's")
      if (wsjcpp_yaml_onlySpaces(m_sValue)) {
        state = WSJCPP_YAML_PARSER_LINE_STATE_STRING_DOUBLE_QUOTES;
      }
      m_sValue += c;
    } else if (c == '\'' && state == WSJCPP_YAML_PARSER_LINE_STATE_VALUE) {
      if (wsjcpp_yaml_onlySpaces(m_sValue)) {
        state = WSJCPP_YAML_PARSER_LINE_STATE_STRING_SINGLE_QUOTES;
      }
      m_sValue += c;
    } else if (c == '\\' && state == WSJCPP_YAML_PARSER_LINE_STATE_STRING_DOUBLE_QUOTES) {
      state = WSJCPP_YAML_PARSER_LINE_STATE_ESCAPING_DOUBLE_QUOTES;
      m_sValue += c;
    } else if (state == WSJCPP_YAML_PARSER_LINE_STATE_ESCAPING_DOUBLE_QUOTES) {
      state = WSJCPP_YAML_PARSER_LINE_STATE_STRING_DOUBLE_QUOTES;
      m_sValue += c;
    } else if (c == '"' && state == WSJCPP_YAML_PARSER_LINE_STATE_STRING_DOUBLE_QUOTES) {
      state = WSJCPP_YAML_PARSER_LINE_STATE_VALUE;
      bQuotedClosed = true;
      m_sValue += c;
    } else if (c == '\'' && state == WSJCPP_YAML_PARSER_LINE_STATE_STRING_SINGLE_QUOTES && i + 1 < sLine.length() &&
               sLine[i + 1] == '\'') {
      // '' is a quote inside a single quoted string, not the end of it: both are taken
      m_sValue += c;
      i++;
      m_sValue += sLine[i];
      cPrev = sLine[i];
    } else if (c == '\'' && state == WSJCPP_YAML_PARSER_LINE_STATE_STRING_SINGLE_QUOTES) {
      state = WSJCPP_YAML_PARSER_LINE_STATE_VALUE;
      bQuotedClosed = true;
      m_sValue += c;
    } else if (c == ':' && state == WSJCPP_YAML_PARSER_LINE_STATE_VALUE) {
      if (m_sTagName.length() == 0 && this->canTagName(m_sValue)) {
        m_sTagName = m_sValue;
        m_sValue = "";         // reset value it was param name
        bQuotedClosed = false; // the value of the name starts
      } else {
        m_sValue += c;
      }
    } else if (state == WSJCPP_YAML_PARSER_LINE_STATE_STRING_DOUBLE_QUOTES ||
               state == WSJCPP_YAML_PARSER_LINE_STATE_STRING_SINGLE_QUOTES) {
      m_sValue += c;
    } else if (state == WSJCPP_YAML_PARSER_LINE_STATE_VALUE) {
      m_sValue += c;
    } else {
      // skip
    }
    cPrev = c;
  }

  if (state == WSJCPP_YAML_PARSER_LINE_STATE_STRING_DOUBLE_QUOTES ||
      state == WSJCPP_YAML_PARSER_LINE_STATE_STRING_SINGLE_QUOTES ||
      state == WSJCPP_YAML_PARSER_LINE_STATE_ESCAPING_DOUBLE_QUOTES ||
      state == WSJCPP_YAML_PARSER_LINE_STATE_ESCAPING_SINGLE_QUOTES) {
    sError = "Line has wrong format.";
    return false;
  }

  // split name and value
  /*for (int i = 0; i < m_sNameAndValue.size(); i++) {
      char c = m_sNameAndValue[i];
      if (c == ':' && m_sName.size() == 0) {
          m_sName = m_sValue;
          m_sValue = "";
      } else {
          m_sValue += c;
      }
  }*/

  m_sTagName = WsjcppYaml::trim(m_sTagName);
  if (m_sTagName.length() > 0 && m_sTagName[0] == '"') {
    m_nNameQuotes = WSJCPP_YAML_QUOTES_DOUBLE;
    std::string sName;
    if (!this->removeStringDoubleQuotes(m_sTagName, sName, sError)) {
      sError += " (line: " + sLine + ")";
      return false;
    }
    m_sTagName = sName;
  }
  if (m_sTagName.length() > 0 && m_sTagName[0] == '\'') {
    m_nNameQuotes = WSJCPP_YAML_QUOTES_SINGLE;
    m_sTagName = removeStringSingleQuotes(m_sTagName);
  }

  m_sValue = WsjcppYaml::trim(m_sValue);
  if (m_sValue.length() > 0 && m_sValue[0] == '"') {
    m_nValueQuotes = WSJCPP_YAML_QUOTES_DOUBLE;
    std::string sValue;
    if (!this->removeStringDoubleQuotes(m_sValue, sValue, sError)) {
      sError += " (line: " + sLine + ")";
      return false;
    }
    m_sValue = sValue;
  }
  if (m_sValue.length() > 0 && m_sValue[0] == '\'') {
    m_nValueQuotes = WSJCPP_YAML_QUOTES_SINGLE;
    m_sValue = removeStringSingleQuotes(m_sValue);
  }

  m_sComment = WsjcppYaml::trim(m_sComment);

  if (m_bArrayItem == false && m_sTagName.length() == 0 && m_sValue.length() > 0) {
    sError = "Value of name can be empty only for array-item (line: " + sLine + ")";
    return false;
  }
  return true;
}

bool WsjcppYamlParsebleLine::canTagName(const std::string &sVal) {
  std::string sTrim = sVal;
  sTrim = WsjcppYaml::trim(sTrim);
  size_t nLen = sTrim.length();
  if (nLen == 0) {
    return false;
  }
  if (sTrim.length() > 0 && sTrim[0] == '"' && sTrim[nLen - 1] == '"') {
    return true;
  }
  if (sTrim.length() > 0 && sTrim[0] == '\'' && sTrim[nLen - 1] == '\'') {
    return true;
  }
  // check illegal char
  for (int i = 0; i < nLen; i++) {
    char c = sTrim[i];
    if (c != '-' && c != '_' && (c < '0' || c > '9') && (c < 'a' || c > 'z') && (c < 'A' || c > 'Z')) {
      return false;
    }
  }
  return true;
}

// The content of a double quoted scalar: the quotes are not a part of it, the escapes are
// decoded the way the YAML specification says (\\ \" \t \n \r \xXX \uXXXX \UXXXXXXXX and the
// rest). An unknown escape is an error
namespace {

// A line break inside a quoted scalar that goes over several lines of the file (nPos is at
// the '\n'): the scalar is folded — one break is a space, and every empty line is a line
// break; the spaces around a break are not a part of the scalar. nTrailingSpaces is the
// number of the spaces and tabs the scalar got last (they are before the break). nPos is
// left on the last character of the break, so the loop of the caller goes on right after it
void wsjcpp_yaml_foldBreak(const std::string &sRaw, size_t &nPos, std::string &sRet, size_t &nTrailingSpaces) {
  if (nTrailingSpaces > 0) {
    if (nTrailingSpaces <= sRet.length()) {
      sRet.erase(sRet.length() - nTrailingSpaces);
    }
    nTrailingSpaces = 0;
  }
  int nEmptyLines = 0;
  while (true) {
    nPos++; // past the line break
    while (nPos + 1 < sRaw.length() && (sRaw[nPos] == ' ' || sRaw[nPos] == '\t')) {
      nPos++; // the indentation of the next line
    }
    if (nPos + 1 < sRaw.length() && sRaw[nPos] == '\n') {
      nEmptyLines++; // an empty line
      continue;
    }
    break;
  }
  nPos--;
  sRet += nEmptyLines == 0 ? " " : std::string(static_cast<size_t>(nEmptyLines), '\n');
}

// The content of a double quoted scalar: the quotes are not a part of it, the escapes are
// decoded the way the YAML specification says (\\ \" \t \n \r \xXX \uXXXX \UXXXXXXXX and the
// rest), and the line breaks of a scalar over several lines are folded. An unknown escape is
// an error. sRaw is the scalar as written: from the quote to the quote
bool wsjcpp_yaml_decodeDoubleQuoted(const std::string &sRaw, std::string &sRet, std::string &sError) {
  sRet = "";
  sError = "";
  if (sRaw.length() < 2 || sRaw[0] != '"' || sRaw[sRaw.length() - 1] != '"') {
    sError = "a double quoted scalar begins and ends with a quote";
    return false;
  }
  size_t n = sRaw.length() - 1; // the closing quote
  size_t nTrailingSpaces = 0;
  for (size_t i = 1; i < n; i++) {
    char c = sRaw[i];
    if (c == '\\' && i + 1 < n && sRaw[i + 1] == '\n') {
      // an escaped line break: nothing for the break itself, an empty line after it is a line break
      int nEmptyLines = 0;
      i++; // on the line break the backslash escapes
      while (true) {
        i++; // past the line break
        while (i + 1 < n && (sRaw[i] == ' ' || sRaw[i] == '\t')) {
          i++; // the indentation of the next line
        }
        if (i + 1 < n && sRaw[i] == '\n') {
          nEmptyLines++; // an empty line
          continue;
        }
        break;
      }
      i--;
      sRet.append(static_cast<size_t>(nEmptyLines), '\n');
      continue;
    }
    if (c == '\\') {
      if (i + 1 >= n) {
        sError = "an escape sequence at the end of the scalar";
        return false;
      }
      i++;
      if (!wsjcpp_yaml_readEscape(sRaw, i, sRet, sError)) {
        return false;
      }
      i--; // the loop adds one: the position is after the escape already
      nTrailingSpaces = 0;
      continue;
    }
    if (c == '\n') {
      wsjcpp_yaml_foldBreak(sRaw, i, sRet, nTrailingSpaces);
      continue;
    }
    sRet += c;
    nTrailingSpaces = (c == ' ' || c == '\t') ? nTrailingSpaces + 1 : 0;
  }
  return true;
}

// The content of a single quoted scalar: there are no escapes in it, only a quote is written
// twice ('' is a quote), a backslash is a character like any other; the line breaks of a
// scalar over several lines are folded the same way
std::string wsjcpp_yaml_decodeSingleQuoted(const std::string &sRaw) {
  if (sRaw.length() < 2 || sRaw[0] != '\'' || sRaw[sRaw.length() - 1] != '\'') {
    return sRaw;
  }
  std::string sRet = "";
  size_t n = sRaw.length() - 1;
  size_t nTrailingSpaces = 0;
  for (size_t i = 1; i < n; i++) {
    char c = sRaw[i];
    if (c == '\'' && i + 1 < n && sRaw[i + 1] == '\'') {
      sRet += '\''; // '' is one quote
      i++;
      nTrailingSpaces = 0;
      continue;
    }
    if (c == '\n') {
      wsjcpp_yaml_foldBreak(sRaw, i, sRet, nTrailingSpaces);
      continue;
    }
    sRet += c;
    nTrailingSpaces = (c == ' ' || c == '\t') ? nTrailingSpaces + 1 : 0;
  }
  return sRet;
}

} // namespace

bool WsjcppYamlParsebleLine::removeStringDoubleQuotes(
  const std::string &sValue, std::string &sRet, std::string &sError
) {
  return wsjcpp_yaml_decodeDoubleQuoted(sValue, sRet, sError);
}

std::string WsjcppYamlParsebleLine::removeStringSingleQuotes(const std::string &sValue) {
  return wsjcpp_yaml_decodeSingleQuoted(sValue);
}

// ---------------------------------------------------------------------
// WsjcppYamlCursor

WsjcppYamlCursor::WsjcppYamlCursor(WsjcppYamlNode *pCurrentNode) {
  initInstance(pCurrentNode);
}

WsjcppYamlCursor::WsjcppYamlCursor() {
  initInstance(WSJCPP_NULL);
}

WsjcppYamlCursor::~WsjcppYamlCursor() {
  // do nothing
}

void WsjcppYamlCursor::initInstance(WsjcppYamlNode *pCurrentNode) {
  m_pCurrentNode = pCurrentNode;
  m_bPending = false;
  m_pParentForNew = WSJCPP_NULL;
  m_nIndexForNew = -1;
  TAG = "WsjcppYamlCursor";
}

WsjcppYamlCursor WsjcppYamlCursor::pendingElement(WsjcppYamlNode *pParent, const std::string &sName) const {
  WsjcppYamlCursor cursor;
  cursor.m_bPending = true;
  cursor.m_pParentForNew = pParent;
  cursor.m_sNameForNew = sName;
  return cursor;
}

WsjcppYamlCursor WsjcppYamlCursor::pendingItem(WsjcppYamlNode *pParent, int idx) const {
  WsjcppYamlCursor cursor;
  cursor.m_bPending = true;
  cursor.m_pParentForNew = pParent;
  cursor.m_nIndexForNew = idx;
  return cursor;
}

WsjcppYamlNode *WsjcppYamlCursor::makePending(bool bAsArray) {
  if (!m_bPending) {
    return m_pCurrentNode;
  }
  m_bPending = false;
  yaml_place_in_file pl;
  WsjcppYamlNode *pItem =
    new WsjcppYamlNode(m_pParentForNew, WSJCPP_NULL, pl, bAsArray ? WSJCPP_YAML_NODE_ARRAY : WSJCPP_YAML_NODE_MAP);
  if (m_nIndexForNew >= 0) {
    m_pParentForNew->appendElement(pItem); // a new item of the array
  } else {
    m_pParentForNew->setElement(m_sNameForNew, pItem); // a new element of the mapping
  }
  m_pCurrentNode = pItem;
  return m_pCurrentNode;
}

WsjcppYamlNode *WsjcppYamlCursor::nodeForValue() {
  if (!m_bPending) {
    return m_pCurrentNode;
  }
  m_bPending = false;
  yaml_place_in_file pl;
  WsjcppYamlNode *pItem = new WsjcppYamlNode(m_pParentForNew, WSJCPP_NULL, pl, WSJCPP_YAML_NODE_VALUE);
  if (m_nIndexForNew >= 0) {
    m_pParentForNew->appendElement(pItem); // a new item of the array
  } else {
    m_pParentForNew->setElement(m_sNameForNew, pItem); // a new element of the mapping
  }
  m_pCurrentNode = pItem;
  return m_pCurrentNode;
}

bool WsjcppYamlCursor::is_int() const {
  return m_pCurrentNode != WSJCPP_NULL && m_pCurrentNode->isValue() && m_pCurrentNode->is_int64();
}

bool WsjcppYamlCursor::is_float() const {
  if (m_pCurrentNode == WSJCPP_NULL || !m_pCurrentNode->isValue() || this->is_int() ||
      m_pCurrentNode->getValueQuotes() != WSJCPP_YAML_QUOTES_NONE) {
    return false;
  }
  // a number with a point or an exponent, made of digits, a sign, a point and an exponent
  std::string sValue = m_pCurrentNode->getValue();
  bool bPointOrExponent = false;
  for (size_t i = 0; i < sValue.length(); i++) {
    char c = sValue[i];
    if (c == '.' || c == 'e' || c == 'E') {
      bPointOrExponent = true;
    } else if (c < '0' || c > '9') {
      if (c != '+' && c != '-') {
        return false;
      }
    }
  }
  if (!bPointOrExponent) {
    return false;
  }
  errno = 0;
  char *pEnd = WSJCPP_NULL;
  std::strtod(sValue.c_str(), &pEnd);
  return pEnd != WSJCPP_NULL && *pEnd == '\0';
}

bool WsjcppYamlCursor::is_bool() const {
  if (m_pCurrentNode == WSJCPP_NULL || !m_pCurrentNode->isValue() ||
      m_pCurrentNode->getValueQuotes() != WSJCPP_YAML_QUOTES_NONE) {
    return false;
  }
  std::string sValue = WsjcppYaml::toLower(m_pCurrentNode->getValue());
  return sValue == "yes" || sValue == "no" || sValue == "on" || sValue == "off" || sValue == "true" ||
         sValue == "false";
}

bool WsjcppYamlCursor::is_string() const {
  return m_pCurrentNode != WSJCPP_NULL && m_pCurrentNode->isValue() && !m_pCurrentNode->is_null() &&
         (m_pCurrentNode->getValueQuotes() != WSJCPP_YAML_QUOTES_NONE ||
          (!this->is_int() && !this->is_float() && !this->is_bool()));
}

bool WsjcppYamlCursor::isNull() const {
  return m_pCurrentNode == WSJCPP_NULL;
}

bool WsjcppYamlCursor::isUndefined() const {
  return m_pCurrentNode != WSJCPP_NULL && m_pCurrentNode->isUndefined();
}

bool WsjcppYamlCursor::isValue() const {
  return m_pCurrentNode != WSJCPP_NULL && m_pCurrentNode->isValue();
}

bool WsjcppYamlCursor::isArray() const {
  return m_pCurrentNode != WSJCPP_NULL && m_pCurrentNode->isArray();
}

size_t WsjcppYamlCursor::size() const {
  return m_pCurrentNode != WSJCPP_NULL && m_pCurrentNode->isArray() ? m_pCurrentNode->getLength() : 0;
}

bool WsjcppYamlCursor::isMap() const {
  return m_pCurrentNode != WSJCPP_NULL && m_pCurrentNode->isMap();
}

std::vector<std::string> WsjcppYamlCursor::keys() const {
  return m_pCurrentNode != WSJCPP_NULL && m_pCurrentNode->isMap() ? m_pCurrentNode->getKeys()
                                                                  : std::vector<std::string>();
}

bool WsjcppYamlCursor::hasKey(const std::string &sKey) const {
  return m_pCurrentNode != WSJCPP_NULL && m_pCurrentNode->isMap() && m_pCurrentNode->hasElement(sKey);
}

// WsjcppYamlCursor &WsjcppYamlCursor::set(const std::string &sName, const std::string &sValue) {
//     return *this;
// }
//
// WsjcppYamlCursor &WsjcppYamlCursor::set(const std::string &sName, int nValue) {
//     return *this;
// }
//
// WsjcppYamlCursor &WsjcppYamlCursor::set(const std::string &sName, bool bValue) {
//     return *this;
// }
//
// WsjcppYamlCursor &WsjcppYamlCursor::remove(const std::string &sKey) {
//     return *this;
// }

std::string WsjcppYamlCursor::comment() {
  return m_pCurrentNode != WSJCPP_NULL ? m_pCurrentNode->getComment() : std::string("");
}

WsjcppYamlCursor &WsjcppYamlCursor::comment(const std::string &sComment) {
  if (m_pCurrentNode != WSJCPP_NULL) {
    m_pCurrentNode->setComment(sComment);
  }
  return *this;
}

std::string WsjcppYamlCursor::valStr() const {
  return m_pCurrentNode != WSJCPP_NULL ? m_pCurrentNode->getValue() : std::string("");
}

WsjcppYamlCursor &WsjcppYamlCursor::val(const std::string &sValue) {
  WsjcppYamlNode *pNode = this->nodeForValue(); // made, when the element was not there yet
  if (pNode != WSJCPP_NULL) {
    pNode->setValue(sValue); // a string made by code: written so that it is read back as it
  }
  return *this;
}

WsjcppYamlCursor &WsjcppYamlCursor::val(const char *sValue) {
  this->val(std::string(sValue));
  return *this;
}

// the getters take what is_int, is_float and is_bool say: a quoted text is a string, a whole
// number is an int (valInt), a number with a point or an exponent is a float (valFloat,
// valDouble) — each of them throws on a value of another kind

int WsjcppYamlCursor::valInt() const {
  if (m_pCurrentNode == WSJCPP_NULL) {
    return 0;
  }
  long long nValue = 0;
  if (!m_pCurrentNode->isValue() || !m_pCurrentNode->is_int64()) {
    throw std::runtime_error(
      TAG + ": valInt, Element must be int (a plain integer) but have a string" + m_pCurrentNode->getForLogFormat()
    );
  }
  m_pCurrentNode->val_int64(nValue);
  if (nValue < -2147483648LL || nValue > 2147483647LL) {
    throw std::runtime_error(TAG + ": valInt, the integer does not fit in an int" + m_pCurrentNode->getForLogFormat());
  }
  return static_cast<int>(nValue);
}

float WsjcppYamlCursor::valFloat() const {
  if (m_pCurrentNode == WSJCPP_NULL) {
    return 0.0f;
  }
  if (!this->is_float()) {
    throw std::runtime_error(
      TAG + ": valFloat, Element must be float (a plain number with a point or an exponent) but have a string" +
      m_pCurrentNode->getForLogFormat()
    );
  }
  return std::strtof(m_pCurrentNode->getValue().c_str(), WSJCPP_NULL);
}

double WsjcppYamlCursor::valDouble() const {
  if (m_pCurrentNode == WSJCPP_NULL) {
    return 0.0;
  }
  if (!this->is_float()) {
    throw std::runtime_error(
      TAG + ": valDouble, Element must be float (a plain number with a point or an exponent) but have a string" +
      m_pCurrentNode->getForLogFormat()
    );
  }
  return std::strtod(m_pCurrentNode->getValue().c_str(), WSJCPP_NULL);
}

WsjcppYamlCursor &WsjcppYamlCursor::val(float nValue) {
  WsjcppYamlNode *pNode = this->nodeForValue();
  if (pNode != WSJCPP_NULL) {
    pNode->set_value_with_quotes(WSJCPP_FLOAT_TO_STR(nValue), WSJCPP_YAML_QUOTES_NONE); // a number
  }
  return *this;
}

WsjcppYamlCursor &WsjcppYamlCursor::val(double nValue) {
  WsjcppYamlNode *pNode = this->nodeForValue();
  if (pNode != WSJCPP_NULL) {
    pNode->set_value_with_quotes(WSJCPP_DOUBLE_TO_STR(nValue), WSJCPP_YAML_QUOTES_NONE); // a number
  }
  return *this;
}

WsjcppYamlCursor &WsjcppYamlCursor::val(int nValue) {
  WsjcppYamlNode *pNode = this->nodeForValue();
  if (pNode != WSJCPP_NULL) {
    pNode->set_value_with_quotes(WSJCPP_INT_TO_STR(nValue), WSJCPP_YAML_QUOTES_NONE); // a number
  }
  return *this;
}

bool WsjcppYamlCursor::valBool() const {
  if (m_pCurrentNode == WSJCPP_NULL) {
    return false;
  }
  if (!this->is_bool()) {
    throw std::runtime_error(
      TAG + ": valBool, Element must be bool written like 'yes', 'no', 'on', 'off', 'true', 'false'" +
      m_pCurrentNode->getForLogFormat()
    );
  }
  std::string sValue = WsjcppYaml::toLower(m_pCurrentNode->getValue());
  return sValue == "yes" || sValue == "true" || sValue == "on";
}

WsjcppYamlCursor &WsjcppYamlCursor::val(bool bValue) {
  WsjcppYamlNode *pNode = this->nodeForValue();
  if (pNode != WSJCPP_NULL) {
    pNode->set_value_with_quotes((bValue ? "yes" : "no"), WSJCPP_YAML_QUOTES_NONE); // a boolean
  }
  return *this;
}

WsjcppYamlNode *WsjcppYamlCursor::node() {
  return m_pCurrentNode;
}

WsjcppYamlCursor WsjcppYamlCursor::operator[](int idx) const {
  WsjcppYamlCursor cursor = *this;
  WsjcppYamlNode *pNode = cursor.makePending(true); // the element named before is an array now
  if (pNode != WSJCPP_NULL && pNode->isArray()) {
    if (idx >= 0 && idx < pNode->getLength()) {
      return WsjcppYamlCursor(pNode->getElement(idx));
    }
    if (idx == pNode->getLength()) {
      return this->pendingItem(pNode, idx); // the next item, not there yet
    }
  }
  return WsjcppYamlCursor();
}

WsjcppYamlCursor WsjcppYamlCursor::operator[](const std::string &sName) const {
  WsjcppYamlCursor cursor = *this;
  WsjcppYamlNode *pNode = cursor.makePending(false); // the element named before is a mapping now
  if (pNode != WSJCPP_NULL && (pNode->isMap() || pNode->isUndefined()) && !pNode->isEmpty()) {
    if (pNode->isMap() && pNode->hasElement(sName)) {
      return WsjcppYamlCursor(pNode->getElement(sName));
    }
    return this->pendingElement(pNode, sName); // not there yet
  }
  return WsjcppYamlCursor();
}

WsjcppYamlCursor WsjcppYamlCursor::operator[](const char *pName) const {
  return (*this)[std::string(pName)];
}

WsjcppYamlCursor &WsjcppYamlCursor::operator=(const char *sVal) {
  return this->val(std::string(sVal));
}

WsjcppYamlCursor &WsjcppYamlCursor::operator=(const std::string &sVal) {
  return this->val(sVal);
}

WsjcppYamlCursor &WsjcppYamlCursor::operator=(const int &nVal) {
  return this->val(nVal);
}

WsjcppYamlCursor &WsjcppYamlCursor::operator=(const bool &bVal) {
  return this->val(bVal);
}

// ---------------------------------------------------------------------
// WsjcppYaml

WsjcppYaml::WsjcppYaml() {
  m_pRoot = new WsjcppYamlNode(WSJCPP_NULL, this, yaml_place_in_file(), WSJCPP_YAML_NODE_MAP);
  TAG = "WsjcppYaml";
  m_pLog = WSJCPP_NULL;
  m_bStartMarker = false;
  m_bEndMarker = false;
}

WsjcppYaml::~WsjcppYaml() {
  delete m_pRoot;
}

void WsjcppYaml::set_logger(IWsjcppYamlLog *pLog) {
  m_pLog = pLog;
}

void WsjcppYaml::clear() {
  delete m_pRoot;
  m_pRoot = new WsjcppYamlNode(WSJCPP_NULL, this, yaml_place_in_file(), WSJCPP_YAML_NODE_MAP);
  m_bStartMarker = false;
  m_bEndMarker = false;
}

bool WsjcppYaml::loadFromFile(const std::string &sFileName, std::string &sError) {
  std::string sTextContent;
  if (!WsjcppYaml::readTextFile(sFileName, sTextContent, sError)) {
    return false;
  }
  return parse(sFileName, sTextContent, sError);
}

std::string WsjcppYaml::documentText() {
  std::string sRet;
  if (m_pRoot->isArray() && m_pRoot->getLength() == 0) {
    sRet = "[]\n";
  } else if (m_pRoot->isMap() && m_pRoot->getKeys().empty() && m_pRoot->getPlaceInFile().getLine() == "{}") {
    sRet = "{}\n";
  } else {
    sRet = m_pRoot->toString() + "\n"; // last empty line must be always
  }
  if (m_bStartMarker) {
    sRet = "---\n" + sRet; // the document began with '---': it begins with it again
  }
  if (m_bEndMarker) {
    sRet += "...\n"; // and it ended with '...': it ends with it again
  }
  return sRet;
}

bool WsjcppYaml::saveToFile(const std::string &sFileName, std::string &sError) {
  std::string sBuffer = this->documentText();
  if (!WsjcppYaml::writeFile(sFileName, sBuffer)) {
    sError = "Could not save to file";
    return false;
  }
  return true;
}

// ---------------------------------------------------------------------

bool WsjcppYaml::loadFromString(const std::string &sBufferName, const std::string &sBuffer, std::string &sError) {
  return parse(sBufferName, sBuffer, sError);
}

bool WsjcppYaml::saveToString(std::string &sBuffer, std::string &sError) {
  // WsjcppLog::warn(TAG, "WsjcppYaml::saveToString");
  sBuffer = this->documentText();
  return true;
}

WsjcppYamlNode *WsjcppYaml::getRoot() {
  return m_pRoot;
}

WsjcppYamlCursor WsjcppYaml::getCursor() const {
  return WsjcppYamlCursor(m_pRoot);
}

WsjcppYamlCursor WsjcppYaml::operator[](int idx) const {
  return this->getCursor()[idx];
}

WsjcppYamlCursor WsjcppYaml::operator[](const std::string &sName) const {
  return this->getCursor()[sName];
}

bool WsjcppYaml::readTextFile(const std::string &sFilename, std::string &sOutputContent, std::string &sError) {
  std::ifstream file_(sFilename.c_str());
  if (!file_) {
    sError = "FAILED could not open file to read " + sFilename;
    return false;
  }

  sOutputContent = std::string((std::istreambuf_iterator<char>(file_)), std::istreambuf_iterator<char>());

  return true;
}

bool WsjcppYaml::writeFile(const std::string &sFilename, const std::string &sContent) {

  // std::ofstream f(sFilename, std::ifstream::in);
  std::ofstream file_(sFilename.c_str(), std::ios::out);
  if (!file_) {
    return false;
  }
  file_ << sContent << std::endl;
  file_.close();
  return true;
}

std::string &WsjcppYaml::ltrim(std::string &str, const std::string &chars) {
  str.erase(0, str.find_first_not_of(chars));
  return str;
}

std::string &WsjcppYaml::rtrim(std::string &str, const std::string &chars) {
  str.erase(str.find_last_not_of(chars) + 1);
  return str;
}

std::string &WsjcppYaml::trim(std::string &str, const std::string &chars) {
  return WsjcppYaml::ltrim(WsjcppYaml::rtrim(str, chars), chars);
}

std::string WsjcppYaml::toLower(const std::string &str) {
  // will worked only with latin
  std::string sRet = str;
  std::transform(sRet.begin(), sRet.end(), sRet.begin(), ::tolower);
  return sRet;
}

// The library prints nothing unless a logger is set (set_logger): its messages go to the
// logger only. A problem of a file is said in sError, with the number of the line

void WsjcppYaml::err(const std::string &TAG, const std::string &sMessage) {
  if (m_pLog) {
    m_pLog->err(TAG, sMessage);
  }
}

void WsjcppYaml::throw_err(const std::string &TAG, const std::string &sMessage) {
  if (m_pLog) {
    m_pLog->throw_err(TAG, sMessage);
    return;
  }
  throw std::runtime_error(TAG + " [critical_error] : " + sMessage);
}

void WsjcppYaml::warn(const std::string &TAG, const std::string &sMessage) {
  if (m_pLog) {
    m_pLog->warn(TAG, sMessage);
  }
}

void WsjcppYaml::info(const std::string &TAG, const std::string &sMessage) {
  if (m_pLog) {
    m_pLog->info(TAG, sMessage);
  }
}

std::vector<std::string> WsjcppYaml::splitToLines(const std::string &sBuffer) {
  std::vector<std::string> vLines;
  std::string sLine = "";
  size_t nSize = sBuffer.length();
  for (int i = 0; i < nSize; i++) {
    char c = sBuffer[i];
    if (c == '\n') {
      vLines.push_back(sLine);
      sLine = "";
    } else {
      sLine += c;
    }
  }
  if (sLine.length() > 0) {
    vLines.push_back(sLine);
  }
  return vLines;
}

// ---------------------------------------------------------------------
// reading a document: the lines of the file into the tree
//
// The parser goes over the lines of the file and builds the tree the way the block structure
// of YAML says: what is a part of what is said by the indentation — a mapping, a sequence or
// a scalar. A key is any scalar (plain, quoted, or written as '? key' with ': value' on the
// next line); a scalar may go over several lines of the file. A problem of the file is an
// error with the number of its line: the parser does not throw

namespace {

// One line of the file as the parser sees it: the lines a scalar goes over are one line here
struct WsjcppYamlSourceLine {
  int nLine;                        // the number of the first line of the file, from 0
  int nIndent;                      // the spaces before the content
  std::string sText;                // the first line as it is in the file
  bool bEmpty;                      // the line holds nothing but spaces, maybe a comment
  std::string sComment;             // the comment of the line without '#'
  std::string sSpacesBeforeComment; // the spaces that stood between the text and '#' (empty: the usual one)
  std::vector<int> vDashes;         // the columns of the '-' the line starts with ('- ', maybe '- - ')
  bool bExplicitKey;                // the line is '? key'
  bool bExplicitValue;              // the line is ': value' — it follows '? key'
  int nContentColumn;               // the column where the key starts, or the value of an array item
  std::string sKey;                 // the key as written: with the quotes when it is quoted
  bool bHasKey;                     // the line is 'key: …' (or an array item holds a mapping: '- key: …')
  std::string sValue; // the value as written, with the quotes when it is quoted; a scalar over several lines holds '\n'
  bool bHasValue;     // there is a scalar on the line: after the key, or the line is a scalar
  bool bEmptyArray;   // the value on the line is '[]'
  bool bEmptyMap;     // the value on the line is '{}'

  WsjcppYamlSourceLine()
      : nLine(0), nIndent(0), bEmpty(true), bExplicitKey(false), bExplicitValue(false), nContentColumn(0),
        bHasKey(false), bHasValue(false), bEmptyArray(false), bEmptyMap(false) {
  }

  // the line holds a value: a scalar, or an empty array or mapping
  bool hasValue() const {
    return bHasValue || bEmptyArray || bEmptyMap;
  }
};

// Reads the lines of the file one by one
class WsjcppYamlLinesReader {
public:
  WsjcppYamlLinesReader(const std::vector<std::string> &vLines)
      : m_vLines(vLines), m_nPos(0), m_bContentSeen(false), m_bStartMarker(false), m_bEndMarker(false),
        m_nBaseIndent(0) {
  }

  // The next line; false when there are no more (then sError says why, when it is an error)
  bool next(WsjcppYamlSourceLine &line, std::string &sError) {
    while (m_nPos < m_vLines.size()) {
      line = WsjcppYamlSourceLine();
      line.nLine = static_cast<int>(m_nPos);
      line.sText = m_vLines[m_nPos];
      this->stripCr(line.sText);
      m_nPos++;
      size_t nIndent = 0;
      while (nIndent < line.sText.length() && line.sText[nIndent] == ' ') {
        nIndent++;
      }
      line.nIndent = static_cast<int>(nIndent);
      std::string sContent = line.sText.substr(nIndent);
      WsjcppYaml::rtrim(sContent); // the spaces and the tabs at the end: a line of them is empty
      if (sContent.empty()) {
        line.bEmpty = true;
        return true;
      }
      if (sContent[0] == '\t') {
        sError = "line " + WSJCPP_INT_TO_STR(line.nLine + 1) + ": a tab may not be used for indentation";
        return false;
      }
      if (sContent[0] == '#') {
        line.bEmpty = true;
        std::string sComment = sContent.substr(1);
        line.sComment = WsjcppYaml::trim(sComment);
        return true;
      }
      // the markers of a document: '---' begins one, '...' ends it
      if (sContent == "---" || sContent.compare(0, 4, "--- ") == 0 || sContent == "...") {
        if (sContent == "...") {
          m_nPos = m_vLines.size(); // the end of the document: what follows is not read
          m_bEndMarker = true;
          return false;
        }
        if (m_bContentSeen) {
          sError = "line " + WSJCPP_INT_TO_STR(line.nLine + 1) + ": a second document in the file is not supported";
          return false;
        }
        if (sContent == "---") {
          m_bStartMarker = true;
          continue;
        }
        // '--- scalar': the root of the document is a scalar, and it stands here
        m_bStartMarker = true;
        line.nIndent += 4;
        sContent = sContent.substr(4);
        size_t nSpaces = 0;
        while (nSpaces < sContent.length() && sContent[nSpaces] == ' ') {
          nSpaces++;
        }
        sContent = sContent.substr(nSpaces);
        line.nIndent += static_cast<int>(nSpaces);
        if (sContent.empty()) {
          line.bEmpty = true;
          return true;
        }
        // the document starts here, on the line of the marker: for the lines that follow, the
        // indent counts from this column, as if the marker was a line of its own
        m_nBaseIndent = line.nIndent;
        line.nIndent = 0;
      } else if (m_nBaseIndent > 0) {
        if (line.nIndent < m_nBaseIndent) {
          sError = "line " + WSJCPP_INT_TO_STR(line.nLine + 1) +
                   ": the line is less indented than the start of the document (after '---')";
          return false;
        }
        line.nIndent -= m_nBaseIndent;
      }
      m_bContentSeen = true;
      line.bEmpty = false;
      int nColumn = line.nIndent;
      m_sRest = sContent;
      // what the line starts with: the '-' of array items, '? ' of an explicit key,
      // ': ' of the value of it
      for (;;) {
        if (m_sRest.empty()) {
          break;
        }
        bool bAlone = m_sRest.length() == 1;
        bool bThenSpace = m_sRest.length() > 1 && (m_sRest[1] == ' ' || m_sRest[1] == '\t');
        if (m_sRest[0] == '-' && (bAlone || bThenSpace)) {
          line.vDashes.push_back(nColumn);
          this->skipPrefix(nColumn);
        } else if (line.vDashes.empty() && m_sRest[0] == '?' && (bAlone || bThenSpace)) {
          line.bExplicitKey = true;
          this->skipPrefix(nColumn);
        } else if (line.vDashes.empty() && m_sRest[0] == ':' && (bAlone || bThenSpace)) {
          line.bExplicitValue = true;
          this->skipPrefix(nColumn);
        } else {
          break;
        }
      }
      line.nContentColumn = nColumn;
      if (m_sRest.empty()) {
        return true; // '-' alone: the item is a block on the following lines, or nothing
      }
      if (line.bExplicitKey) {
        // the key takes the rest of the line
        line.bHasKey = true;
        if (m_sRest[0] == '"' || m_sRest[0] == '\'') {
          if (!this->readQuoted(line.sKey, sError, line.nLine)) {
            return false;
          }
          if (!this->skipSpacesAndComment(line, sError)) {
            return false;
          }
        } else {
          line.sKey = m_sRest;
          m_sRest = "";
        }
        return true;
      }
      if (m_sRest[0] == '"' || m_sRest[0] == '\'') {
        // a quoted scalar: the key, when ':' follows it, or the value itself
        std::string sRaw;
        if (!this->readQuoted(sRaw, sError, line.nLine)) {
          return false;
        }
        size_t n = 0;
        while (n < m_sRest.length() && (m_sRest[n] == ' ' || m_sRest[n] == '\t')) {
          n++;
        }
        bool bColon = n < m_sRest.length() && m_sRest[n] == ':'; // '"key": value', also '"key":value'
        if (bColon) {
          line.sKey = sRaw;
          line.bHasKey = true;
          m_sRest = m_sRest.substr(n + 1);
          this->skipSpaces();
          return this->readValuePart(line, sError);
        }
        m_sRest = m_sRest.substr(n);
        if (!this->skipSpacesAndComment(line, sError)) {
          return false;
        }
        line.sValue = sRaw;
        line.bHasValue = true;
        return true;
      }
      // a plain line: 'key: value' — the colon is followed by a space or ends the
      // line — or a scalar (a comment ends it: ' #')
      for (size_t j = 0; j < m_sRest.length(); j++) {
        char c = m_sRest[j];
        if (c == ':' && (j + 1 == m_sRest.length() || m_sRest[j + 1] == ' ' || m_sRest[j + 1] == '\t')) {
          line.sKey = m_sRest.substr(0, j);
          WsjcppYaml::rtrim(line.sKey);
          line.bHasKey = true;
          m_sRest = m_sRest.substr(j + 1);
          this->skipSpaces();
          break;
        }
        if (c == '#' && j > 0 && (m_sRest[j - 1] == ' ' || m_sRest[j - 1] == '\t')) {
          break; // a comment: the line is a scalar
        }
      }
      return this->readValuePart(line, sError);
    }
    return false;
  }

private:
  const std::vector<std::string> &m_vLines;
  size_t m_nPos;       // the next line of the file to look at
  std::string m_sRest; // what is left of the line being read
  bool m_bContentSeen; // a line with content was read: '---' after it is a second document

public:
  bool m_bStartMarker; // the document began with '---'
  bool m_bEndMarker;   // the document ended with '...'
  int m_nBaseIndent;   // the document began on the line of '---': the indents count from there

  static void stripCr(std::string &sLine) {
    if (!sLine.empty() && sLine[sLine.length() - 1] == '\r') {
      sLine.erase(sLine.length() - 1);
    }
  }

  std::string m_sSpacesSkipped; // the spaces the last skipPrefix or skipSpaces took out

  // removes the first character (the '-', '?' or ':') and the spaces after it
  void skipPrefix(int &nColumn) {
    m_sRest.erase(0, 1);
    nColumn++;
    size_t n = 0;
    while (n < m_sRest.length() && (m_sRest[n] == ' ' || m_sRest[n] == '\t')) {
      n++;
    }
    m_sSpacesSkipped = m_sRest.substr(0, n);
    m_sRest.erase(0, n);
    nColumn += static_cast<int>(n);
  }

  void skipSpaces() {
    size_t n = 0;
    while (n < m_sRest.length() && (m_sRest[n] == ' ' || m_sRest[n] == '\t')) {
      n++;
    }
    m_sSpacesSkipped = m_sRest.substr(0, n);
    m_sRest = m_sRest.substr(n);
  }

  // After a quoted scalar only a comment may stand
  bool skipSpacesAndComment(WsjcppYamlSourceLine &line, std::string &sError) {
    this->skipSpaces();
    if (m_sRest.empty()) {
      return true;
    }
    if (m_sRest[0] != '#') {
      sError = "line " + WSJCPP_INT_TO_STR(line.nLine + 1) + ": a text stands after a quoted scalar";
      return false;
    }
    std::string sComment = m_sRest.substr(1);
    line.sComment = WsjcppYaml::trim(sComment);
    line.sSpacesBeforeComment = m_sSpacesSkipped;
    m_sRest = "";
    return true;
  }

  // A quoted scalar as written, from the quote to the quote; it may go over the lines
  // of the file (they are joined with '\n', the indentation of the next line is kept:
  // the decoder strips it)
  bool readQuoted(std::string &sRaw, std::string &sError, int nLine) {
    char cQuote = m_sRest[0];
    sRaw = "";
    for (;;) {
      size_t i = 0;
      bool bClosed = false;
      while (i < m_sRest.length()) {
        char c = m_sRest[i];
        if (i == 0) { // the opening quote
          sRaw += c;
          i++;
          continue;
        }
        if (cQuote == '"' && c == '\\' && i + 1 < m_sRest.length()) {
          sRaw += m_sRest.substr(i, 2);
          i += 2;
          continue;
        }
        if (cQuote == '\'' && c == '\'' && i + 1 < m_sRest.length() && m_sRest[i + 1] == '\'') {
          sRaw += "''";
          i += 2;
          continue;
        }
        sRaw += c;
        i++;
        if (c == cQuote) {
          bClosed = true;
          break;
        }
      }
      if (bClosed) {
        m_sRest = m_sRest.substr(i);
        std::string sValue;
        std::string sDecodeError;
        if (cQuote == '"' && !wsjcpp_yaml_decodeDoubleQuoted(sRaw, sValue, sDecodeError)) {
          sError = "line " + WSJCPP_INT_TO_STR(nLine + 1) + ": " + sDecodeError;
          return false;
        }
        return true;
      }
      // the scalar goes over the next line of the file
      if (m_nPos >= m_vLines.size()) {
        sError = "line " + WSJCPP_INT_TO_STR(nLine + 1) + ": the quoted scalar is not closed";
        return false;
      }
      m_sRest = m_vLines[m_nPos];
      this->stripCr(m_sRest);
      WsjcppYaml::rtrim(m_sRest);
      m_nPos++;
      sRaw += "\n";
    }
  }

  // The value of the line: what stands after 'key:' (or after '-' or ':'): a scalar —
  // plain, quoted, maybe over several lines — or nothing; and the comment of the line
  bool readValuePart(WsjcppYamlSourceLine &line, std::string &sError) {
    if (m_sRest.empty()) {
      return true;
    }
    if (m_sRest[0] == '#') {
      std::string sComment = m_sRest.substr(1);
      line.sComment = WsjcppYaml::trim(sComment);
      line.sSpacesBeforeComment = m_sSpacesSkipped;
      m_sRest = "";
      return true;
    }
    if (m_sRest[0] == '"' || m_sRest[0] == '\'') {
      std::string sRaw;
      if (!this->readQuoted(sRaw, sError, line.nLine)) {
        return false;
      }
      if (!this->skipSpacesAndComment(line, sError)) {
        return false;
      }
      line.sValue = sRaw;
      line.bHasValue = true;
      return true;
    }
    if (m_sRest[0] == '[' || m_sRest[0] == '{') {
      if (m_sRest == "[]") {
        line.bEmptyArray = true; // an empty array
      } else if (m_sRest == "{}") {
        line.bEmptyMap = true; // an empty mapping
      } else {
        // a collection in one line ('["6379"]'): it is kept as it is written — the
        // value is the text of it (a collection in one line is not taken apart yet)
        line.sValue = m_sRest;
        line.bHasValue = true;
      }
      m_sRest = "";
      return true;
    }
    if ((m_sRest[0] == '|' || m_sRest[0] == '>') && m_sRest.find_first_not_of("|>0123456789+- ") == std::string::npos) {
      sError = "line " + WSJCPP_INT_TO_STR(line.nLine + 1) + ": a block scalar (| or >) is not supported yet";
      return false;
    }
    // a plain scalar: up to ' #', maybe over several lines of the file
    std::string sValue = m_sRest;
    m_sRest = "";
    size_t nComment = std::string::npos;
    for (size_t j = 1; j < sValue.length(); j++) {
      if (sValue[j] == '#' && (sValue[j - 1] == ' ' || sValue[j - 1] == '\t')) {
        nComment = j;
        break;
      }
    }
    if (nComment != std::string::npos) {
      std::string sComment = sValue.substr(nComment + 1);
      line.sComment = WsjcppYaml::trim(sComment);
      size_t nSpacesStart = nComment; // the spaces (or tabs) between the text and '#'
      while (nSpacesStart > 0 && (sValue[nSpacesStart - 1] == ' ' || sValue[nSpacesStart - 1] == '\t')) {
        nSpacesStart--;
      }
      line.sSpacesBeforeComment = sValue.substr(nSpacesStart, nComment - nSpacesStart);
      sValue = sValue.substr(0, nComment);
      WsjcppYaml::rtrim(sValue);
    }
    // The lines that go on with the scalar are more indented than what the scalar
    // belongs to: than the key (a value), than the '-' (an item of an array); a scalar
    // on its own goes on with the lines of its own indentation
    int nMinIndent = line.nIndent;
    if (line.bHasKey) {
      nMinIndent = line.nContentColumn + 1;
    } else if (!line.vDashes.empty()) {
      nMinIndent = line.vDashes[line.vDashes.size() - 1] + 1;
    }
    for (;;) {
      size_t nLook = m_nPos;
      int nEmptyLines = 0;
      while (nLook < m_vLines.size()) {
        std::string sNext = m_vLines[nLook];
        this->stripCr(sNext);
        WsjcppYaml::trim(sNext);
        if (!sNext.empty()) {
          break;
        }
        nEmptyLines++;
        nLook++;
      }
      if (nLook >= m_vLines.size()) {
        break;
      }
      std::string sNext = m_vLines[nLook];
      this->stripCr(sNext);
      WsjcppYaml::rtrim(sNext);
      size_t nNextIndent = 0;
      while (nNextIndent < sNext.length() && sNext[nNextIndent] == ' ') {
        nNextIndent++;
      }
      if (static_cast<int>(nNextIndent) < nMinIndent || nNextIndent >= sNext.length()) {
        break; // a line of something else, or the end of the scalar
      }
      char cFirst = sNext[nNextIndent];
      if (cFirst == '#' || cFirst == '\t' || sNext.compare(nNextIndent, 3, "---") == 0 ||
          sNext.compare(nNextIndent, 3, "...") == 0) {
        break;
      }
      // A line with 'key: value', or with a comment, can not go on with a plain
      // scalar: it is a line of something else (and what follows is an error of the
      // indentation). The line of an item of an array can not go on with the scalar
      // of the item before it
      bool bSomethingElse = false;
      for (size_t j = nNextIndent; j < sNext.length() && !bSomethingElse; j++) {
        char c = sNext[j];
        bSomethingElse = (c == ':' && (j + 1 == sNext.length() || sNext[j + 1] == ' ' || sNext[j + 1] == '\t')) ||
                         (c == '#' && j > nNextIndent && (sNext[j - 1] == ' ' || sNext[j - 1] == '\t'));
      }
      if (!line.vDashes.empty() && cFirst == '-' &&
          (nNextIndent + 1 == sNext.length() || sNext[nNextIndent + 1] == ' ' || sNext[nNextIndent + 1] == '\t')) {
        bSomethingElse = true;
      }
      if (bSomethingElse) {
        break;
      }
      sValue += (nEmptyLines == 0 ? " " : std::string(static_cast<size_t>(nEmptyLines), '\n'));
      sValue += WsjcppYaml::trim(sNext);
      m_nPos = nLook + 1;
    }
    line.sValue = sValue;
    line.bHasValue = true;
    return true;
  }
};

// Builds the tree from the lines of the file
class WsjcppYamlTreeBuilder {
public:
  WsjcppYamlTreeBuilder(
    WsjcppYaml *pYaml, const std::string &sFileName, const std::vector<WsjcppYamlSourceLine> &vLines
  )
      : m_pYaml(pYaml), m_sFileName(sFileName), m_vLines(vLines), m_nPos(0) {
  }

  // pRoot is a fresh undefined node: it becomes what the document is — a mapping, an
  // array or a scalar; an empty file is an empty mapping
  bool build(WsjcppYamlNode *pRoot, std::string &sError) {
    int nRootIndent = 0;
    for (size_t i = 0; i < m_vLines.size(); i++) {
      if (!m_vLines[i].bEmpty) {
        nRootIndent = m_vLines[i].nIndent;
        break;
      }
    }
    std::vector<int> vRoot;
    vRoot.push_back(nRootIndent);
    this->takeEmptyLines(pRoot, vRoot);
    if (m_nPos < m_vLines.size()) {
      this->flushPending(pRoot, vRoot);
      const WsjcppYamlSourceLine &line = m_vLines[m_nPos];
      if (!line.vDashes.empty()) {
        pRoot->doArray();
        if (!this->parseArray(pRoot, 0, vRoot, nRootIndent)) {
          sError = m_sError;
          return false;
        }
      } else if (line.bHasKey) {
        pRoot->doMap();
        if (!this->parseMapping(pRoot, nRootIndent, vRoot)) {
          sError = m_sError;
          return false;
        }
      } else if (line.bExplicitValue) {
        this->fail(line, "': value' stands without '? key' before it");
        sError = m_sError;
        return false;
      } else if (line.hasValue()) {
        pRoot->setPlaceInFile(this->place(line)); // the root knows how it was written: '[]', '{}', '123'
        this->applyScalar(pRoot, line);
        m_nPos++;
      } else {
        this->fail(line, "expected a mapping, an array or a scalar");
        sError = m_sError;
        return false;
      }
    }
    this->takeEmptyLines(pRoot, vRoot);
    this->flushPending(pRoot, vRoot);
    if (m_nPos < m_vLines.size()) {
      this->fail(m_vLines[m_nPos], "the line is not a part of the document: a wrong indentation");
      sError = m_sError;
      return false;
    }
    if (pRoot->isUndefined()) {
      pRoot->doMap(); // nothing in the file
    }
    sError = m_sError;
    return true;
  }

private:
  WsjcppYaml *m_pYaml;
  std::string m_sFileName;
  const std::vector<WsjcppYamlSourceLine> &m_vLines;
  size_t m_nPos;                                // the next line to build in
  std::vector<WsjcppYamlSourceLine> m_vPending; // empty lines waiting for the line after them
  std::string m_sError;

  yaml_place_in_file place(const WsjcppYamlSourceLine &line) const {
    return yaml_place_in_file(m_sFileName, line.nLine, line.sText);
  }

  void fail(const WsjcppYamlSourceLine &line, const std::string &sWhat) {
    if (m_sError.empty()) {
      m_sError = "line " + WSJCPP_INT_TO_STR(line.nLine + 1) + ": " + sWhat;
    }
  }

  // the stack of the indents of a level that is nDiff columns deeper
  static std::vector<int> deeper(const std::vector<int> &vIndents, int nDiff) {
    std::vector<int> vRet = vIndents;
    vRet.push_back(nDiff);
    return vRet;
  }

  // The scalar of the line (it has one) as the value of pNode
  // The value the line holds becomes the value of pNode (a fresh undefined node): '[]' is an
  // empty array, '{}' is an empty mapping, the rest is a scalar
  void applyScalar(WsjcppYamlNode *pNode, const WsjcppYamlSourceLine &line) {
    if (line.bEmptyArray) {
      pNode->doArray();
      this->commentFromLine(pNode, line);
      return;
    }
    if (line.bEmptyMap) {
      pNode->doMap();
      this->commentFromLine(pNode, line);
      return;
    }
    pNode->doValue();
    this->setScalar(pNode, line);
  }

  // The comment of the line on the node, with the spaces that stood before its '#': the
  // line is written back the way it was
  void commentFromLine(WsjcppYamlNode *pNode, const WsjcppYamlSourceLine &line) {
    pNode->setComment(line.sComment);
    if (!line.sSpacesBeforeComment.empty()) {
      pNode->set_comment_spacing(line.sSpacesBeforeComment);
    }
  }

  void setScalar(WsjcppYamlNode *pNode, const WsjcppYamlSourceLine &line) {
    std::string sValue = line.sValue;
    wsjcpp::WsjcppYamlQuotes nQuotes = WSJCPP_YAML_QUOTES_NONE;
    std::string sError;
    if (!line.sValue.empty() && line.sValue[0] == '"') {
      nQuotes = WSJCPP_YAML_QUOTES_DOUBLE;
      wsjcpp_yaml_decodeDoubleQuoted(line.sValue, sValue, sError);
    } else if (!line.sValue.empty() && line.sValue[0] == '\'') {
      nQuotes = WSJCPP_YAML_QUOTES_SINGLE;
      sValue = wsjcpp_yaml_decodeSingleQuoted(line.sValue);
    }
    pNode->set_value_with_quotes(sValue, nQuotes); // as it was written in the file
    this->commentFromLine(pNode, line);
  }

  // The name of the key of the line, and the quotes it was written with
  static std::string keyName(const WsjcppYamlSourceLine &line, wsjcpp::WsjcppYamlQuotes &nQuotes) {
    nQuotes = WSJCPP_YAML_QUOTES_NONE;
    std::string sName = line.sKey;
    std::string sError;
    if (!line.sKey.empty() && line.sKey[0] == '"') {
      nQuotes = WSJCPP_YAML_QUOTES_DOUBLE;
      wsjcpp_yaml_decodeDoubleQuoted(line.sKey, sName, sError);
    } else if (!line.sKey.empty() && line.sKey[0] == '\'') {
      nQuotes = WSJCPP_YAML_QUOTES_SINGLE;
      sName = wsjcpp_yaml_decodeSingleQuoted(line.sKey);
    }
    return sName;
  }

  // -----------------------------------------------------------------
  // the empty lines and the comment lines

  void addEmptyNode(WsjcppYamlNode *pContainer, const WsjcppYamlSourceLine &line, const std::vector<int> &vIndents) {
    WsjcppYamlNode *pNode = new WsjcppYamlNode(pContainer, m_pYaml, this->place(line), WSJCPP_YAML_NODE_EMPTY);
    this->commentFromLine(pNode, line);
    pNode->setNodeIndents(vIndents);
    pContainer->appendElement(pNode);
  }

  // The lines that waited: they are a part of pContainer (they stood before the line
  // that is a part of it)
  void flushPending(WsjcppYamlNode *pContainer, const std::vector<int> &vIndents) {
    for (size_t i = 0; i < m_vPending.size(); i++) {
      this->addEmptyNode(pContainer, m_vPending[i], vIndents);
    }
    m_vPending.clear();
  }

  // The empty lines and the comment lines before the next line with content. An empty
  // line is a part of what the next line is a part of: it waits. A comment goes the
  // same way — unless the next line is less indented than it: then the comment closes
  // the block it stands in, and it is a part of pContainer
  void takeEmptyLines(WsjcppYamlNode *pContainer, const std::vector<int> &vIndents) {
    while (m_nPos < m_vLines.size() && m_vLines[m_nPos].bEmpty) {
      const WsjcppYamlSourceLine &line = m_vLines[m_nPos];
      bool bToContainer = false;
      if (!line.sComment.empty()) {
        size_t nNext = m_nPos + 1;
        while (nNext < m_vLines.size() && m_vLines[nNext].bEmpty) {
          nNext++;
        }
        bToContainer = nNext >= m_vLines.size() || m_vLines[nNext].nIndent < line.nIndent;
      }
      if (bToContainer) {
        this->flushPending(pContainer, vIndents);
        this->addEmptyNode(pContainer, line, vIndents);
      } else {
        m_vPending.push_back(line);
      }
      m_nPos++;
    }
  }

  // -----------------------------------------------------------------
  // the entries of a mapping

  // The entry of pMap: the line is 'key: …' (it is read: m_nPos is after it). vIndents
  // is the stack of the indents of the elements of pMap
  bool addEntry(WsjcppYamlNode *pMap, const WsjcppYamlSourceLine &line, const std::vector<int> &vIndents) {
    wsjcpp::WsjcppYamlQuotes nNameQuotes;
    std::string sName = this->keyName(line, nNameQuotes);
    if (pMap->hasElement(sName)) {
      this->fail(
        line,
        "the key '" + sName + "' is already there, on the line " +
          WSJCPP_INT_TO_STR(pMap->getElement(sName)->getNumberOfLine() + 1)
      );
      return false;
    }
    WsjcppYamlNode *pNode = new WsjcppYamlNode(pMap, m_pYaml, this->place(line), WSJCPP_YAML_NODE_UNDEFINED);
    pNode->setName(sName, nNameQuotes);
    this->commentFromLine(pNode, line);
    pNode->setNodeIndents(vIndents);
    pMap->setElement(sName, pNode);
    if (line.hasValue()) {
      this->applyScalar(pNode, line);
      return true;
    }
    return this->fillFromNextLines(pNode, line.nContentColumn, vIndents, true);
  }

  // The entry written as '? key' on one line and ': value' on the next one (PyYAML
  // writes a key longer than 128 characters this way)
  bool addExplicitEntry(
    WsjcppYamlNode *pMap, const WsjcppYamlSourceLine &keyLine, int nIndent, const std::vector<int> &vIndents
  ) {
    this->takeEmptyLines(pMap, vIndents);
    if (m_nPos >= m_vLines.size() || !m_vLines[m_nPos].bExplicitValue || m_vLines[m_nPos].nIndent != nIndent) {
      this->fail(keyLine, "expected ': value' on the next line after '? key'");
      return false;
    }
    const WsjcppYamlSourceLine &line = m_vLines[m_nPos];
    this->flushPending(pMap, vIndents);
    m_nPos++;
    wsjcpp::WsjcppYamlQuotes nNameQuotes;
    std::string sName = this->keyName(keyLine, nNameQuotes);
    if (pMap->hasElement(sName)) {
      this->fail(
        keyLine,
        "the key '" + sName + "' is already there, on the line " +
          WSJCPP_INT_TO_STR(pMap->getElement(sName)->getNumberOfLine() + 1)
      );
      return false;
    }
    // the value is a scalar, or a mapping (an array) that begins on the line of the ':'
    WsjcppYamlNode *pNode = new WsjcppYamlNode(pMap, m_pYaml, this->place(keyLine), WSJCPP_YAML_NODE_UNDEFINED);
    pNode->setName(sName, nNameQuotes);
    this->commentFromLine(pNode, line);
    pNode->setNodeIndents(vIndents);
    pMap->setElement(sName, pNode);
    if (!line.vDashes.empty()) {
      // the value is an array whose first item stands on the line of the ':'
      return this->startArrayOnLine(pNode, line, line.nIndent, vIndents, 0);
    }
    if (line.bHasKey) {
      // the value is a mapping whose first entry stands on the line of the ':'
      return this->fillFromLine(pNode, line, line.nIndent, vIndents, 0);
    }
    if (line.hasValue()) {
      this->applyScalar(pNode, line);
      return true;
    }
    return this->fillFromNextLines(pNode, nIndent, vIndents, true);
  }

  // The lines with the elements of pMap on the column nIndent. vIndents is the stack of
  // the indents of the elements. The lines that are not elements of pMap are left
  bool parseMapping(WsjcppYamlNode *pMap, int nIndent, const std::vector<int> &vIndents) {
    for (;;) {
      this->takeEmptyLines(pMap, vIndents);
      if (m_nPos >= m_vLines.size()) {
        return true;
      }
      const WsjcppYamlSourceLine &line = m_vLines[m_nPos];
      if (line.nIndent != nIndent || !line.vDashes.empty()) {
        return true;
      }
      if (line.bExplicitValue) {
        this->fail(line, "': value' stands without '? key' before it");
        return false;
      }
      if (!line.bHasKey) {
        this->fail(line, "expected 'key: value'");
        return false;
      }
      this->flushPending(pMap, vIndents);
      m_nPos++;
      if (line.bExplicitKey) {
        if (!this->addExplicitEntry(pMap, line, nIndent, vIndents)) {
          return false;
        }
      } else {
        if (!this->addEntry(pMap, line, vIndents)) {
          return false;
        }
      }
    }
  }

  // -----------------------------------------------------------------
  // the items of an array

  // The lines with the items of pArray: their '-' is on the column nIndent (the first
  // of them is the current line). nArrayColumn is the column of pArray (of its key, or
  // of the '-' it is the item of), vIndents the stack of the indents of pArray as an
  // element of what holds it. The lines that are not items are left
  bool parseArray(WsjcppYamlNode *pArray, int nArrayColumn, const std::vector<int> &vIndents, int nIndent) {
    std::vector<int> vItems = this->deeper(vIndents, nIndent - nArrayColumn);
    for (;;) {
      this->takeEmptyLines(pArray, vItems);
      if (m_nPos >= m_vLines.size()) {
        return true;
      }
      const WsjcppYamlSourceLine &line = m_vLines[m_nPos];
      if (line.nIndent != nIndent || line.vDashes.empty() || line.vDashes[0] != nIndent) {
        return true;
      }
      this->flushPending(pArray, vItems);
      m_nPos++;
      WsjcppYamlNode *pItem = new WsjcppYamlNode(pArray, m_pYaml, this->place(line), WSJCPP_YAML_NODE_UNDEFINED);
      pItem->setNodeIndents(vItems);
      pArray->appendElement(pItem);
      // an item takes a block on the following lines only when it is deeper than its '-':
      // an array on that column holds the next items
      if (!this->fillFromLine(pItem, line, nIndent, vItems, 0, false)) {
        return false;
      }
      if (pItem->isUndefined()) {
        // '-' alone (maybe with a comment): the item is an empty value, the way it
        // always was in the library
        pItem->doValue();
        pItem->set_value_with_quotes("", WSJCPP_YAML_QUOTES_NONE);
      }
    }
  }

  // -----------------------------------------------------------------
  // one node

  // What stands on the line (it is read: m_nPos is after it) becomes pNode, a fresh
  // undefined node that stands on the column nNodeColumn: the items of an array one
  // inside the other ('- - a'), a mapping, a scalar — or nothing, then the node is a
  // block on the following lines. nDash is the number of the '-' of the line pNode is
  // the item of (0 when the line is not an array item). vIndents is the stack of the
  // indents of pNode as an element of what holds it
  // bArrayOnColumn: an array on the column of the node is the value of the node (it is
  // the value of a key: PyYAML writes an array under its key this way) — for an item of
  // an array it is false: there the next items are on that column
  bool fillFromLine(
    WsjcppYamlNode *pNode,
    const WsjcppYamlSourceLine &line,
    int nNodeColumn,
    const std::vector<int> &vIndents,
    size_t nDash,
    bool bArrayOnColumn = true
  ) {
    if (nDash + 1 < line.vDashes.size()) {
      // '- - a': an array inside the array; its first item stands after the second '-'
      return this->startArrayOnLine(pNode, line, nNodeColumn, vIndents, nDash + 1);
    }
    if (line.bHasKey) {
      pNode->doMap();
      std::vector<int> vInner = this->deeper(vIndents, line.nContentColumn - nNodeColumn);
      if (!this->addEntry(pNode, line, vInner)) {
        return false;
      }
      return this->parseMapping(pNode, line.nContentColumn, vInner);
    }
    if (line.hasValue()) {
      this->applyScalar(pNode, line);
      return true;
    }
    this->commentFromLine(pNode, line); // '-' alone, maybe with a comment
    return this->fillFromNextLines(pNode, nNodeColumn, vIndents, bArrayOnColumn);
  }

  // The line holds the '-' of an item (the number nDash of them on the line) and pNode
  // is the array of the items: the array begins on this line, its first item stands
  // after that '-'
  bool startArrayOnLine(
    WsjcppYamlNode *pNode,
    const WsjcppYamlSourceLine &line,
    int nNodeColumn,
    const std::vector<int> &vIndents,
    size_t nDash
  ) {
    pNode->doArray();
    int nItemColumn = line.vDashes[nDash];
    std::vector<int> vItems = this->deeper(vIndents, nItemColumn - nNodeColumn);
    WsjcppYamlNode *pItem = new WsjcppYamlNode(pNode, m_pYaml, this->place(line), WSJCPP_YAML_NODE_UNDEFINED);
    pItem->setNodeIndents(vItems);
    pNode->appendElement(pItem);
    if (!this->fillFromLine(pItem, line, nItemColumn, vItems, nDash, false)) {
      return false;
    }
    return this->parseArray(pNode, nNodeColumn, vIndents, nItemColumn);
  }

  // pNode is a node without a value on its line (an undefined node on the column
  // nNodeColumn): its value is what stands on the following lines, deeper — or an array
  // on the same column as the node (bArrayOnColumn: PyYAML writes an array under its key
  // this way); or there is nothing, and the node stays undefined (null)
  bool
  fillFromNextLines(WsjcppYamlNode *pNode, int nNodeColumn, const std::vector<int> &vIndents, bool bArrayOnColumn) {
    size_t nNext = m_nPos;
    while (nNext < m_vLines.size() && m_vLines[nNext].bEmpty) {
      nNext++;
    }
    if (nNext >= m_vLines.size()) {
      return true;
    }
    const WsjcppYamlSourceLine &next = m_vLines[nNext];
    if (next.nIndent > nNodeColumn || (bArrayOnColumn && next.nIndent == nNodeColumn && !next.vDashes.empty())) {
      if (!next.vDashes.empty()) {
        pNode->doArray();
        return this->parseArray(pNode, nNodeColumn, vIndents, next.nIndent);
      }
      if (next.bHasKey && !next.bExplicitValue) {
        pNode->doMap();
        return this->parseMapping(pNode, next.nIndent, this->deeper(vIndents, next.nIndent - nNodeColumn));
      }
      if (!next.bExplicitValue) {
        // a scalar on the following lines (the empty lines before it are not kept:
        // the value is written on the line of its key)
        this->applyScalar(pNode, next);
        m_nPos = nNext + 1;
        return true;
      }
      this->fail(next, "': value' stands without '? key' before it");
      return false;
    }
    return true;
  }
};

} // namespace

bool WsjcppYaml::parse(const std::string &sFileName, const std::string &sBuffer, std::string &sError) {
  this->clear();
  sError = "";
  try {
    delete m_pRoot; // the empty mapping clear() made: the document is built from an undefined root
    m_pRoot = new WsjcppYamlNode(WSJCPP_NULL, this, yaml_place_in_file(), WSJCPP_YAML_NODE_UNDEFINED);
    m_pRoot->setPlaceInFile(yaml_place_in_file(sFileName, 0, ""));
    // the byte order mark at the beginning of the file (editors on windows add it) is not
    // a part of the first name
    std::string sText = sBuffer;
    if (sText.length() >= 3 && sText[0] == '\xEF' && sText[1] == '\xBB' && sText[2] == '\xBF') {
      sText = sText.substr(3);
    }
    std::vector<std::string> vFileLines = this->splitToLines(sText);
    WsjcppYamlLinesReader reader(vFileLines);
    m_bStartMarker = false;
    m_bEndMarker = false;
    std::vector<WsjcppYamlSourceLine> vLines;
    for (;;) {
      WsjcppYamlSourceLine line;
      std::string sLineError;
      if (!reader.next(line, sLineError)) {
        if (!sLineError.empty()) {
          sError = sFileName + ":" + sLineError;
          return false;
        }
        break;
      }
      vLines.push_back(line);
    }
    m_bStartMarker = reader.m_bStartMarker;
    m_bEndMarker = reader.m_bEndMarker;
    WsjcppYamlTreeBuilder builder(this, sFileName, vLines);
    if (!builder.build(m_pRoot, sError)) {
      sError = sFileName + ":" + sError;
      return false;
    }
  } catch (const std::exception &e) {
    // the parser is not expected to throw on a file; should it still, it is an error of the file
    sError = sFileName + ": the document could not be read: " + e.what();
    return false;
  }
  return true;
}

// ---------------------------------------------------------------------
// the layer of values

bool yaml_value::is_null() const {
  return type == SCALAR && !quoted &&
         (scalar.empty() || scalar == "null" || scalar == "Null" || scalar == "NULL" || scalar == "~");
}

yaml_value *yaml_value::find(const std::string &sKey) {
  for (size_t i = 0; i < map.size(); i++) {
    if (map[i].first == sKey) {
      return &map[i].second;
    }
  }
  return WSJCPP_NULL;
}

const yaml_value *yaml_value::find(const std::string &sKey) const {
  for (size_t i = 0; i < map.size(); i++) {
    if (map[i].first == sKey) {
      return &map[i].second;
    }
  }
  return WSJCPP_NULL;
}

void yaml_value::set(const std::string &sKey, const yaml_value &value) {
  type = MAP;
  for (size_t i = 0; i < map.size(); i++) {
    if (map[i].first == sKey) {
      map[i].second = value;
      return;
    }
  }
  map.push_back(std::make_pair(sKey, value));
}

bool yaml_value::remove(const std::string &sKey) {
  for (size_t i = 0; i < map.size(); i++) {
    if (map[i].first == sKey) {
      map.erase(map.begin() + static_cast<long>(i));
      return true;
    }
  }
  return false;
}

bool yaml_value::to_long_long(long long &nValue) const {
  // an integer as YAML knows it: a sign and nothing but digits (the way a number is written
  // by make_number and by YAML), and it must fit in a long long
  nValue = 0;
  if (type != SCALAR || quoted || scalar.empty()) {
    return false;
  }
  size_t nStart = (scalar[0] == '-' || scalar[0] == '+') ? 1 : 0;
  if (nStart >= scalar.length()) {
    return false; // the sign alone
  }
  for (size_t i = nStart; i < scalar.length(); i++) {
    if (scalar[i] < '0' || scalar[i] > '9') {
      return false;
    }
  }
  errno = 0;
  char *pEnd = WSJCPP_NULL;
  long long nResult = std::strtoll(scalar.c_str(), &pEnd, 10);
  if (errno != 0 || pEnd == WSJCPP_NULL || *pEnd != '\0') {
    return false; // too big
  }
  nValue = nResult;
  return true;
}

yaml_value yaml_value::make_map() {
  yaml_value value;
  value.type = MAP;
  return value;
}

yaml_value yaml_value::make_sequence() {
  yaml_value value;
  value.type = SEQUENCE;
  return value;
}

yaml_value yaml_value::make_string(const std::string &sText) {
  yaml_value value;
  value.type = SCALAR;
  value.scalar = sText;
  value.quoted = true;
  return value;
}

yaml_value yaml_value::make_number(long long nNumber) {
  yaml_value value;
  value.type = SCALAR;
  value.scalar = std::to_string(nNumber);
  value.quoted = false;
  return value;
}

// a number as hex, in lower case (the way the escapes of the double quoted scalar of the
// layer of values are written)
static std::string wsjcpp_yaml_hex_lower(unsigned int nValue, int nDigits) {
  char sBuffer[16];
  snprintf(sBuffer, sizeof(sBuffer), "%0*x", nDigits, nValue);
  return std::string(sBuffer);
}

// The length of the utf-8 sequence that starts at nPos (and its code point); 0 when the bytes
// are not a sequence
static size_t wsjcpp_yaml_utf8_sequence_length(const std::string &s, size_t nPos, unsigned int &nCodePoint) {
  unsigned char c = static_cast<unsigned char>(s[nPos]);
  size_t nLength = 0;
  unsigned int nCode = 0;
  if (c < 0x80) {
    nLength = 1;
    nCode = c;
  } else if ((c & 0xE0) == 0xC0) {
    nLength = 2;
    nCode = c & 0x1F;
  } else if ((c & 0xF0) == 0xE0) {
    nLength = 3;
    nCode = c & 0x0F;
  } else if ((c & 0xF8) == 0xF0) {
    nLength = 4;
    nCode = c & 0x07;
  }
  if (nLength == 0 || nPos + nLength > s.length()) {
    return 0;
  }
  for (size_t i = 1; i < nLength; i++) {
    unsigned char cNext = static_cast<unsigned char>(s[nPos + i]);
    if ((cNext & 0xC0) != 0x80) {
      return 0;
    }
    nCode = (nCode << 6) | (cNext & 0x3F);
  }
  nCodePoint = nCode;
  return nLength;
}

std::string quote(const std::string &sValue) {
  std::string sRet = "\"";
  size_t i = 0;
  while (i < sValue.length()) {
    unsigned char c = static_cast<unsigned char>(sValue[i]);
    if (c == '\\') {
      sRet += "\\\\";
      i++;
    } else if (c == '"') {
      sRet += "\\\"";
      i++;
    } else if (c == '\n') {
      sRet += "\\n";
      i++;
    } else if (c == '\r') {
      sRet += "\\r";
      i++;
    } else if (c == '\t') {
      sRet += "\\t";
      i++;
    } else if (c < 0x20 || c == 0x7F) {
      sRet += "\\x" + wsjcpp_yaml_hex_lower(c, 2);
      i++;
    } else if (c < 0x80) {
      sRet += static_cast<char>(c);
      i++;
    } else {
      // a sequence of utf-8: as it is, except the characters a YAML reader may take for
      // something else (the controls of the second half, the byte order mark, the
      // non-characters): they are written as \uXXXX
      unsigned int nCodePoint = 0;
      size_t nLength = wsjcpp_yaml_utf8_sequence_length(sValue, i, nCodePoint);
      if (nLength == 0) {
        sRet += "\\x" + wsjcpp_yaml_hex_lower(c, 2);
        i++;
      } else if ((nCodePoint >= 0x80 && nCodePoint <= 0x9F) || nCodePoint == 0xFEFF ||
                 (nCodePoint >= 0xFFFE && nCodePoint <= 0xFFFF)) {
        sRet += "\\u" + wsjcpp_yaml_hex_lower(nCodePoint, 4);
        i += nLength;
      } else {
        sRet.append(sValue, i, nLength);
        i += nLength;
      }
    }
  }
  sRet += "\"";
  return sRet;
}

// The tree of nodes as plain values; the lines that hold nothing are left out
static void wsjcpp_yaml_node_to_value(WsjcppYamlNode *pNode, yaml_value &value) {
  if (pNode->isValue()) {
    value.type = yaml_value::SCALAR;
    value.scalar = pNode->getValue();
    value.quoted = pNode->getValueQuotes() != WSJCPP_YAML_QUOTES_NONE;
    return;
  }
  if (pNode->isArray()) {
    value.type = yaml_value::SEQUENCE;
    std::vector<WsjcppYamlNode *> vItems = pNode->get_elements();
    value.seq.resize(vItems.size());
    for (size_t i = 0; i < vItems.size(); i++) {
      wsjcpp_yaml_node_to_value(vItems[i], value.seq[i]);
    }
    return;
  }
  if (pNode->isMap()) {
    value.type = yaml_value::MAP;
    std::vector<WsjcppYamlNode *> vItems = pNode->get_elements();
    for (size_t i = 0; i < vItems.size(); i++) {
      yaml_value item;
      wsjcpp_yaml_node_to_value(vItems[i], item);
      value.map.push_back(std::make_pair(vItems[i]->getName(), item));
    }
    return;
  }
  // nothing after the colon: a scalar that says nothing
  value.type = yaml_value::SCALAR;
  value.scalar = "";
  value.quoted = false;
}

bool parse(const std::string &sText, yaml_value &root, std::string &sError) {
  WsjcppYaml yaml;
  if (!yaml.loadFromString("yaml", sText, sError)) {
    return false;
  }
  root = yaml_value();
  wsjcpp_yaml_node_to_value(yaml.getRoot(), root);
  return true;
}

// the values as a document

static std::string wsjcpp_yaml_spaces(int nCount) {
  return std::string(static_cast<size_t>(nCount), ' ');
}

static void wsjcpp_yaml_write_node(const yaml_value &node, int nIndent, std::string &sOut);

static void wsjcpp_yaml_write_scalar(const yaml_value &value, std::string &sOut) {
  sOut += value.quoted ? quote(value.scalar) : value.scalar;
}

static void wsjcpp_yaml_write_sequence(const yaml_value &node, int nIndent, std::string &sOut) {
  for (size_t i = 0; i < node.seq.size(); i++) {
    const yaml_value &item = node.seq[i];
    sOut += wsjcpp_yaml_spaces(nIndent) + "- ";
    if (item.is_scalar()) {
      wsjcpp_yaml_write_scalar(item, sOut);
      sOut += '\n';
    } else if (item.is_sequence() && item.seq.empty()) {
      sOut += "[]\n";
    } else if (item.is_map() && item.map.empty()) {
      sOut += "{}\n";
    } else {
      sOut += '\n';
      wsjcpp_yaml_write_node(item, nIndent + 2, sOut);
    }
  }
}

static void wsjcpp_yaml_write_node(const yaml_value &node, int nIndent, std::string &sOut) {
  if (node.is_scalar()) {
    sOut += wsjcpp_yaml_spaces(nIndent);
    wsjcpp_yaml_write_scalar(node, sOut);
    sOut += '\n';
    return;
  }
  if (node.is_sequence()) {
    wsjcpp_yaml_write_sequence(node, nIndent, sOut);
    return;
  }
  for (size_t i = 0; i < node.map.size(); i++) {
    sOut += wsjcpp_yaml_spaces(nIndent) + quote(node.map[i].first) + ":";
    const yaml_value &value = node.map[i].second;
    if (value.is_scalar()) {
      sOut += ' ';
      wsjcpp_yaml_write_scalar(value, sOut);
      sOut += '\n';
    } else if (value.is_sequence()) {
      if (value.seq.empty()) {
        sOut += " []\n";
      } else {
        sOut += '\n';
        wsjcpp_yaml_write_sequence(value, nIndent, sOut);
      }
    } else if (value.is_map()) {
      if (value.map.empty()) {
        sOut += " {}\n";
      } else {
        sOut += '\n';
        wsjcpp_yaml_write_node(value, nIndent + 2, sOut);
      }
    }
  }
}

std::string to_string(const yaml_value &root) {
  std::string sOut;
  if (root.is_map() && root.map.empty()) {
    return "{}\n";
  }
  if (root.is_sequence() && root.seq.empty()) {
    return "[]\n";
  }
  wsjcpp_yaml_write_node(root, 0, sOut);
  return sOut;
}

} // namespace wsjcpp
