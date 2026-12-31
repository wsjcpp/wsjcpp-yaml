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

#include "sea5kg_yaml.h"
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

namespace sea5kg {

namespace yaml_helpers {

static std::string int_to_str(int number) {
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

static std::string float_to_str(float number) {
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

static std::string double_to_str(double number) {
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

std::vector<std::string> split_to_lines(const std::string &str_buf) {
  std::vector<std::string> lines;
  std::string line = "";
  size_t sz = str_buf.length();
  for (int i = 0; i < sz; i++) {
    char c = str_buf[i];
    if (c == '\n') {
      lines.push_back(line);
      line = "";
    } else {
      line += c;
    }
  }
  if (line.length() > 0) {
    lines.push_back(line);
  }
  return lines;
}

int hex_value(char c) {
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

std::string hex(unsigned int nValue, int nDigits) {
  char sBuffer[16];
  snprintf(sBuffer, sizeof(sBuffer), "%0*X", nDigits, nValue); // the capital letters, like PyYAML writes
  return std::string(sBuffer);
}

// one utf-8 encoded character for the code point
std::string utf8(unsigned int nCodePoint) {
  std::string ret;
  if (nCodePoint <= 0x7F) {
    ret += static_cast<char>(nCodePoint);
  } else if (nCodePoint <= 0x7FF) {
    ret += static_cast<char>(0xC0 | (nCodePoint >> 6));
    ret += static_cast<char>(0x80 | (nCodePoint & 0x3F));
  } else if (nCodePoint <= 0xFFFF) {
    ret += static_cast<char>(0xE0 | (nCodePoint >> 12));
    ret += static_cast<char>(0x80 | ((nCodePoint >> 6) & 0x3F));
    ret += static_cast<char>(0x80 | (nCodePoint & 0x3F));
  } else if (nCodePoint <= 0x10FFFF) {
    ret += static_cast<char>(0xF0 | (nCodePoint >> 18));
    ret += static_cast<char>(0x80 | ((nCodePoint >> 12) & 0x3F));
    ret += static_cast<char>(0x80 | ((nCodePoint >> 6) & 0x3F));
    ret += static_cast<char>(0x80 | (nCodePoint & 0x3F));
  }
  return ret;
}

// nDigits of hex digits at nPos as a code point; nPos is left after them
bool read_hex(const std::string &sValue, size_t &nPos, int nDigits, unsigned int &nCodePoint) {
  if (nPos + nDigits > sValue.length()) {
    return false;
  }
  unsigned int nValue = 0;
  for (int i = 0; i < nDigits; i++) {
    int nHex = yaml_helpers::hex_value(sValue[nPos + i]);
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
bool read_escape(const std::string &sValue, size_t &nPos, std::string &sRet, std::string &sError) {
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
    sRet += yaml_helpers::utf8(0x85);
    break; // next line
  case '_':
    sRet += yaml_helpers::utf8(0xA0);
    break; // non-breaking space
  case 'L':
    sRet += yaml_helpers::utf8(0x2028);
    break; // line separator
  case 'P':
    sRet += yaml_helpers::utf8(0x2029);
    break; // paragraph separator
  case 'x':
  case 'u':
  case 'U': {
    int nDigits = c == 'x' ? 2 : (c == 'u' ? 4 : 8);
    unsigned int nCodePoint = 0;
    if (!yaml_helpers::read_hex(sValue, nPos, nDigits, nCodePoint)) {
      sError = std::string("'\\") + c + "' is not followed by " + yaml_helpers::int_to_str(nDigits) + " hex digits";
      return false;
    }
    // a code point above 0xFFFF may be written as a pair of surrogates
    if (c == 'u' && nCodePoint >= 0xD800 && nCodePoint <= 0xDBFF && nPos + 1 < sValue.length() &&
        sValue[nPos] == '\\' && sValue[nPos + 1] == 'u') {
      size_t nSaved = nPos;
      nPos += 2;
      unsigned int nLow = 0;
      if (yaml_helpers::read_hex(sValue, nPos, 4, nLow) && nLow >= 0xDC00 && nLow <= 0xDFFF) {
        nCodePoint = 0x10000 + ((nCodePoint - 0xD800) << 10) + (nLow - 0xDC00);
      } else {
        nPos = nSaved;
      }
    }
    if (nCodePoint > 0x10FFFF) {
      sError = "'\\U" + yaml_helpers::hex(nCodePoint, 8) + "' is above 0x10FFFF";
      return false;
    }
    sRet += yaml_helpers::utf8(nCodePoint);
    break;
  }
  default:
    sError = std::string("unknown escape sequence '\\") + c + "'";
    return false;
  }
  return true;
}

// one character of a double quoted scalar as it has to be written (for escaping_string)
void escape_char(unsigned char c, std::string &sRet) {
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
      sRet += "\\x" + yaml_helpers::hex(c, 2);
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
bool needs_quotes(const std::string &sValue) {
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
  std::string sLower = yaml::toLower(sValue);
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

// The content of a double quoted scalar: the quotes are not a part of it, the escapes are
// decoded the way the YAML specification says (\\ \" \t \n \r \xXX \uXXXX \UXXXXXXXX and the
// rest). An unknown escape is an error

// A line break inside a quoted scalar that goes over several lines of the file (nPos is at
// the '\n'): the scalar is folded — one break is a space, and every empty line is a line
// break; the spaces around a break are not a part of the scalar. nTrailingSpaces is the
// number of the spaces and tabs the scalar got last (they are before the break). nPos is
// left on the last character of the break, so the loop of the caller goes on right after it
void fold_break(const std::string &sRaw, size_t &nPos, std::string &sRet, size_t &nTrailingSpaces) {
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
bool decode_double_quoted(const std::string &sRaw, std::string &sRet, std::string &sError) {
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
      if (!yaml_helpers::read_escape(sRaw, i, sRet, sError)) {
        return false;
      }
      i--; // the loop adds one: the position is after the escape already
      nTrailingSpaces = 0;
      continue;
    }
    if (c == '\n') {
      yaml_helpers::fold_break(sRaw, i, sRet, nTrailingSpaces);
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
std::string decode_single_quoted(const std::string &sRaw) {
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
      yaml_helpers::fold_break(sRaw, i, sRet, nTrailingSpaces);
      continue;
    }
    sRet += c;
    nTrailingSpaces = (c == ' ' || c == '\t') ? nTrailingSpaces + 1 : 0;
  }
  return sRet;
}

// a number as hex, in lower case (the way the escapes of the double quoted scalar of the
// layer of values are written)
static std::string hex_lower(unsigned int nValue, int nDigits) {
  char sBuffer[16];
  snprintf(sBuffer, sizeof(sBuffer), "%0*x", nDigits, nValue);
  return std::string(sBuffer);
}

// The length of the utf-8 sequence that starts at nPos (and its code point); 0 when the bytes
// are not a sequence
static size_t utf8_sequence_length(const std::string &s, size_t nPos, unsigned int &nCodePoint) {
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

// The tree of nodes as plain values; the lines that hold nothing are left out
static void node_to_value(yaml_node *pNode, yaml_value &value) {
  if (pNode->is_value()) {
    value.type = yaml_value::SCALAR;
    value.scalar = pNode->get_value();
    value.quoted = pNode->get_value_quotes() != SEA5KG_YAML_QUOTES_NONE || pNode->is_block();
    return;
  }
  if (pNode->is_array()) {
    value.type = yaml_value::SEQUENCE;
    std::vector<yaml_node *> vItems = pNode->get_elements();
    value.seq.resize(vItems.size());
    for (size_t i = 0; i < vItems.size(); i++) {
      yaml_helpers::node_to_value(vItems[i], value.seq[i]);
    }
    return;
  }
  if (pNode->is_map()) {
    value.type = yaml_value::MAP;
    std::vector<yaml_node *> vItems = pNode->get_elements();
    for (size_t i = 0; i < vItems.size(); i++) {
      yaml_value item;
      yaml_helpers::node_to_value(vItems[i], item);
      value.map.push_back(std::make_pair(vItems[i]->get_name(), item));
    }
    return;
  }
  // nothing after the colon: a scalar that says nothing
  value.type = yaml_value::SCALAR;
  value.scalar = "";
  value.quoted = false;
}

static std::string spaces(int nCount) {
  return std::string(static_cast<size_t>(nCount), ' ');
}

static void write_node(const yaml_value &node, int nIndent, std::string &sOut);

static void write_scalar(const yaml_value &value, std::string &sOut) {
  sOut += value.quoted ? quote(value.scalar) : value.scalar;
}

static void write_sequence(const yaml_value &node, int nIndent, std::string &sOut) {
  for (size_t i = 0; i < node.seq.size(); i++) {
    const yaml_value &item = node.seq[i];
    sOut += spaces(nIndent) + "- ";
    if (item.is_scalar()) {
      write_scalar(item, sOut);
      sOut += '\n';
    } else if (item.is_sequence() && item.seq.empty()) {
      sOut += "[]\n";
    } else if (item.is_map() && item.map.empty()) {
      sOut += "{}\n";
    } else {
      sOut += '\n';
      write_node(item, nIndent + 2, sOut);
    }
  }
}

static void write_node(const yaml_value &node, int nIndent, std::string &sOut) {
  if (node.is_scalar()) {
    sOut += yaml_helpers::spaces(nIndent);
    write_scalar(node, sOut);
    sOut += '\n';
    return;
  }
  if (node.is_sequence()) {
    yaml_helpers::write_sequence(node, nIndent, sOut);
    return;
  }
  for (size_t i = 0; i < node.map.size(); i++) {
    sOut += yaml_helpers::spaces(nIndent) + quote(node.map[i].first) + ":";
    const yaml_value &value = node.map[i].second;
    if (value.is_scalar()) {
      sOut += ' ';
      write_scalar(value, sOut);
      sOut += '\n';
    } else if (value.is_sequence()) {
      if (value.seq.empty()) {
        sOut += " []\n";
      } else {
        sOut += '\n';
        yaml_helpers::write_sequence(value, nIndent, sOut);
      }
    } else if (value.is_map()) {
      if (value.map.empty()) {
        sOut += " {}\n";
      } else {
        sOut += '\n';
        write_node(value, nIndent + 2, sOut);
      }
    }
  }
}

} // namespace yaml_helpers

// ---------------------------------------------------------------------
// yaml_place_in_file

yaml_place_in_file::yaml_place_in_file() {
  m_filename = "";
  m_line_number = 0;
  m_line = "";
}

yaml_place_in_file::yaml_place_in_file(const std::string &sFilename, int line_number, const std::string &sLine) {
  m_filename = sFilename;
  m_line_number = line_number;
  m_line = sLine;
}

std::string yaml_place_in_file::get_filename() const {
  return m_filename;
}

void yaml_place_in_file::set_filename(const std::string &sFilename) {
  m_filename = sFilename;
}

int yaml_place_in_file::get_line_number() const {
  return m_line_number;
}

void yaml_place_in_file::set_line_number(int line_number) {
  m_line_number = line_number;
}

std::string yaml_place_in_file::get_line() const {
  return m_line;
}

void yaml_place_in_file::set_line(const std::string &sLine) {
  m_line = sLine;
}

std::string yaml_place_in_file::get_for_log_format() {
  return "(" + m_filename + ":" + yaml_helpers::int_to_str(m_line_number + 1) + "): " + m_line;
}

// ---------------------------------------------------------------------
// yaml_node

#if defined(__CODEGEARC__) && !defined(_WIN64)
#define YAML_NULL NULL
#else
#define YAML_NULL nullptr
#endif

yaml_node::yaml_node(
  yaml_node *pParent, yaml_logger *pLog, const yaml_place_in_file &placeInFile, yaml_node_type nItemType
) {
  m_pParent = pParent;
  m_pLog = pLog;
  m_placeInFile.set_filename(placeInFile.get_filename());
  m_placeInFile.set_line(placeInFile.get_line());
  m_placeInFile.set_line_number(placeInFile.get_line_number());
  m_nItemType = nItemType;
  m_nValueQuotes = SEA5KG_YAML_QUOTES_NONE;
  m_nNameQuotes = SEA5KG_YAML_QUOTES_NONE;
  m_sSpacesBeforeComment = " ";
  m_b_indent_set = false;
  m_bFlow = false;
  m_bFlowDirty = false;
  m_bBlock = false;
  m_sBlockTrailing = "";
  this->default_indent(); // a node made by code: two spaces deeper than the node it is attached to
  // TODO get child indent

  TAG = "yaml_node";
}

yaml_node::~yaml_node() {
  for (unsigned int i = 0; i < m_vObjects.size(); i++) {
    delete m_vObjects[i];
  }
  m_vObjects.clear();
}

yaml_node *yaml_node::get_parent() {
  return m_pParent;
}

yaml_place_in_file yaml_node::get_place_in_file() {
  return m_placeInFile;
}

void yaml_node::set_place_in_file(const yaml_place_in_file &placeInFile) {
  m_placeInFile.set_filename(placeInFile.get_filename());
  m_placeInFile.set_line(placeInFile.get_line());
  m_placeInFile.set_line_number(placeInFile.get_line_number());
}

void yaml_node::set_comment_spacing(const std::string &sSpaces) {
  m_sSpacesBeforeComment = sSpaces;
}

void yaml_node::set_comment(const std::string &sComment) {
  m_comment = sComment;
}

std::string yaml_node::get_comment() {
  return m_comment;
}

void yaml_node::set_name(const std::string &sName, yaml_quotes nNameQuotes) {
  this->mark_flow_dirty(); // a collection in brackets that holds this node changed
  if (nNameQuotes == SEA5KG_YAML_QUOTES_NONE && this->made_by_code() && yaml_helpers::needs_quotes(sName)) {
    nNameQuotes = SEA5KG_YAML_QUOTES_DOUBLE; // a name made by code that can not stand as it is
  }
  // an element of a map that is renamed: the index of the map must learn the new name
  if (m_pParent != YAML_NULL && m_pParent->is_map() && m_sName != sName && m_pParent->m_mapIndex.count(m_sName) > 0) {
    m_sName = sName;
    m_nNameQuotes = nNameQuotes;
    m_pParent->rebuild_index();
    return;
  }
  m_sName = sName;
  if (m_sName.find('\n') != std::string::npos) {
    // automaticly set quotes double for escaping
    nNameQuotes = SEA5KG_YAML_QUOTES_DOUBLE;
  }
  m_nNameQuotes = nNameQuotes;
}

std::string yaml_node::get_name() {
  return m_sName;
}

yaml_quotes yaml_node::get_name_quotes() {
  return m_nNameQuotes;
}

bool yaml_node::is_empty() {
  return m_nItemType == SEA5KG_YAML_NODE_EMPTY;
}

void yaml_node::do_empty() {
  if (m_nItemType == SEA5KG_YAML_NODE_UNDEFINED) {
    m_nItemType = SEA5KG_YAML_NODE_EMPTY;
  } else {
    throw std::runtime_error(TAG + ": Element already defined as '" + this->get_node_type_as_string() + "'");
  }
}

bool yaml_node::is_undefined() {
  return m_nItemType == SEA5KG_YAML_NODE_UNDEFINED;
}

void yaml_node::do_array() {
  if (m_nItemType == SEA5KG_YAML_NODE_UNDEFINED) {
    m_nItemType = SEA5KG_YAML_NODE_ARRAY;
  } else {
    throw std::runtime_error(TAG + ": Element already defined as '" + this->get_node_type_as_string() + "'");
  }
}

void yaml_node::do_map() {
  if (m_nItemType == SEA5KG_YAML_NODE_UNDEFINED) {
    m_nItemType = SEA5KG_YAML_NODE_MAP;
  } else {
    throw std::runtime_error(TAG + ": Element already defined as '" + this->get_node_type_as_string() + "'");
  }
}

void yaml_node::do_value() {
  if (m_nItemType == SEA5KG_YAML_NODE_UNDEFINED) {
    m_nItemType = SEA5KG_YAML_NODE_VALUE;
  } else {
    throw std::runtime_error(TAG + ": Element already defined as '" + this->get_node_type_as_string() + "'");
  }
}

bool yaml_node::is_map() {
  return m_nItemType == SEA5KG_YAML_NODE_MAP;
}

bool yaml_node::has_element(const std::string &sName) {
  if (m_nItemType != SEA5KG_YAML_NODE_MAP) {
    throw std::runtime_error(TAG + ": has_element('" + sName + "'): Element must be map");
  }
  return m_mapIndex.find(sName) != m_mapIndex.end();
}

yaml_node *yaml_node::get_element(const std::string &sName) {
  if (m_nItemType != SEA5KG_YAML_NODE_MAP) {
    throw std::runtime_error(TAG + ": get_element (" + sName + "): Element must be map " + this->get_for_log_format());
  }
  std::unordered_map<std::string, size_t>::iterator it = m_mapIndex.find(sName);
  if (it == m_mapIndex.end()) {
    throw_error(TAG + "Element '" + sName + "' not found for " + this->get_for_log_format());
    return YAML_NULL;
  }
  return m_vObjects[it->second];
}

yaml_node *yaml_node::find_element(const std::string &sName) {
  if (m_nItemType != SEA5KG_YAML_NODE_MAP) {
    return YAML_NULL;
  }
  std::unordered_map<std::string, size_t>::iterator it = m_mapIndex.find(sName);
  return it == m_mapIndex.end() ? YAML_NULL : m_vObjects[it->second];
}

void yaml_node::rebuild_index() {
  m_mapIndex.clear();
  for (size_t i = 0; i < m_vObjects.size(); i++) {
    if (!m_vObjects[i]->is_empty()) {
      m_mapIndex[m_vObjects[i]->get_name()] = i;
    }
  }
}

bool yaml_node::is_null() {
  if (m_nItemType == SEA5KG_YAML_NODE_UNDEFINED) {
    return true;
  }
  if (m_bBlock) {
    return false; // a block scalar is a string, even when its block is empty
  }
  if (m_nItemType != SEA5KG_YAML_NODE_VALUE || m_nValueQuotes != SEA5KG_YAML_QUOTES_NONE) {
    return false;
  }
  // null is written as null, Null or NULL (and as ~)
  return m_sValue.empty() || m_sValue == "~" || m_sValue == "null" || m_sValue == "Null" || m_sValue == "NULL";
}

bool yaml_node::is_int64() {
  long long nValue = 0;
  return this->val_int64(nValue);
}

bool yaml_node::val_int64(long long &nValue) {
  nValue = 0;
  if (m_nItemType != SEA5KG_YAML_NODE_VALUE || m_nValueQuotes != SEA5KG_YAML_QUOTES_NONE || m_sValue.empty()) {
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
  char *pEnd = YAML_NULL;
  long long nParsed = std::strtoll(m_sValue.c_str(), &pEnd, 10);
  if (errno != 0 || pEnd == YAML_NULL || *pEnd != '\0') {
    return false; // too big for a long long
  }
  nValue = nParsed;
  return true;
}

std::vector<yaml_node *> yaml_node::get_elements() {
  std::vector<yaml_node *> vRet;
  for (size_t i = 0; i < m_vObjects.size(); i++) {
    if (!m_vObjects[i]->is_empty()) {
      vRet.push_back(m_vObjects[i]);
    }
  }
  return vRet;
}

yaml_node *yaml_node::clone(yaml_node *pParent) {
  yaml_place_in_file pl;
  yaml_node *pCopy = new yaml_node(pParent, m_pLog, pl, m_nItemType);
  pCopy->set_place_in_file(m_placeInFile);
  pCopy->m_sName = m_sName;
  pCopy->m_nNameQuotes = m_nNameQuotes;
  pCopy->m_sValue = m_sValue;
  pCopy->m_nValueQuotes = m_nValueQuotes;
  pCopy->m_comment = m_comment;
  pCopy->m_sSpacesBeforeComment = m_sSpacesBeforeComment;
  pCopy->m_nNodeDiffIndent = m_nNodeDiffIndent;
  pCopy->m_sNodeDiffIndent = m_sNodeDiffIndent;
  pCopy->m_nNodeIndent = m_nNodeIndent;
  pCopy->m_b_indent_set = m_b_indent_set;
  pCopy->m_bFlow = m_bFlow;
  pCopy->m_bFlowDirty = m_bFlowDirty;
  pCopy->m_sFlowText = m_sFlowText;
  pCopy->m_bBlock = m_bBlock;
  pCopy->m_sBlockHeader = m_sBlockHeader;
  pCopy->m_sBlockBody = m_sBlockBody;
  pCopy->m_sBlockTrailing = m_sBlockTrailing;
  for (size_t i = 0; i < m_vObjects.size(); i++) {
    pCopy->m_vObjects.push_back(m_vObjects[i]->clone(pCopy));
  }
  pCopy->rebuild_index();
  return pCopy;
}

bool yaml_node::set_element(const std::string &sName, yaml_node *pItem) {
  this->mark_flow_dirty(); // the collection is changed
  if (m_nItemType == SEA5KG_YAML_NODE_UNDEFINED) {
    m_nItemType = SEA5KG_YAML_NODE_MAP; // change item type to map on first element
  }

  if (m_nItemType != SEA5KG_YAML_NODE_MAP) {
    throw std::runtime_error(
      TAG + ": set_element, Element must be 'map' for " + pItem->get_place_in_file().get_for_log_format()
    );
  }

  // the element gets its name, when it has none (the quotes it was given are kept)
  if (pItem->get_name() != sName) {
    pItem->set_name(sName, pItem->get_name_quotes());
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

void yaml_node::default_indent() {
  // two spaces deeper than the node it is attached to; a node of the root of the document (the
  // root has no parent of its own) stands on the first column
  m_nNodeDiffIndent = (m_pParent != YAML_NULL && m_pParent->get_parent() != YAML_NULL) ? 2 : 0;
  m_sNodeDiffIndent = m_nNodeDiffIndent == 2 ? "  " : "";
  m_nNodeIndent = (m_pParent != YAML_NULL ? m_pParent->get_node_indent() : 0) + m_nNodeDiffIndent;
  // the nodes made by code inside this one follow it: a map made by hand and attached to the
  // document gets its indent here, and its elements too
  for (size_t i = 0; i < m_vObjects.size(); i++) {
    if (!m_vObjects[i]->m_b_indent_set) {
      m_vObjects[i]->default_indent();
    }
  }
}

bool yaml_node::remove_element(const std::string &sName) {
  this->mark_flow_dirty(); // the collection is changed
  if (m_nItemType != SEA5KG_YAML_NODE_MAP) {
    throw std::runtime_error(TAG + ": remove_element: Element must be map");
  }
  std::unordered_map<std::string, size_t>::iterator itIndex = m_mapIndex.find(sName);
  if (itIndex == m_mapIndex.end()) {
    return false;
  }
  yaml_node *pItem = m_vObjects[itIndex->second];
  m_vObjects.erase(m_vObjects.begin() + static_cast<std::ptrdiff_t>(itIndex->second));
  delete pItem;
  rebuild_index(); // the places of the elements after it moved
  return true;
}

std::vector<std::string> yaml_node::get_keys() {
  if (m_nItemType != SEA5KG_YAML_NODE_MAP) {
    throw std::runtime_error(TAG + ": get_keys: Element must be map");
  }
  std::vector<std::string> vKeys;
  for (unsigned int i = 0; i < m_vObjects.size(); i++) {
    yaml_node *pItem = m_vObjects[i];
    if (pItem->is_value() || pItem->is_map() || pItem->is_array() || pItem->is_undefined()) {
      std::string sName = pItem->get_name();
      vKeys.push_back(sName);
    }
  }
  return vKeys;
}

bool yaml_node::set_element_value(
  const std::string &sName, const std::string &sValue, yaml_quotes nNameQuotes, yaml_quotes nValueQuotes
) {
  if (m_nItemType == SEA5KG_YAML_NODE_UNDEFINED) {
    m_nItemType = SEA5KG_YAML_NODE_MAP; // change item type to map on first element
  }

  if (m_nItemType != SEA5KG_YAML_NODE_MAP) {
    throw std::runtime_error(
      TAG + ": set_element, Element must be 'map' for " + this->get_place_in_file().get_for_log_format()
    );
  }

  if (this->has_element(sName)) {
    yaml_node *pItem = this->get_element(sName);
    pItem->set_value(sValue, nValueQuotes);
  } else {
    yaml_place_in_file pl;
    yaml_node *pNewItem = new yaml_node(this, m_pLog, pl, SEA5KG_YAML_NODE_VALUE);
    pNewItem->set_name(sName, nNameQuotes);
    pNewItem->set_value(sValue, nValueQuotes);
    this->set_element(sName, pNewItem);
  }
  return true;
}

bool yaml_node::create_element_map(const std::string &sName, yaml_quotes nNameQuotes) {
  if (m_nItemType != SEA5KG_YAML_NODE_MAP) {
    throw std::runtime_error(
      TAG + ": create_element_map, Element must be 'map' for " + this->get_place_in_file().get_for_log_format()
    );
  }
  if (this->has_element(sName)) {
    return false; // already exists
  }
  yaml_place_in_file pl;
  yaml_node *pNewItem = new yaml_node(this, m_pLog, pl, SEA5KG_YAML_NODE_MAP);
  pNewItem->set_name(sName, nNameQuotes);
  // pNewItem->set_node_indents({2});
  this->set_element(sName, pNewItem);
  return true;
}

yaml_node *yaml_node::create_element_map() {
  if (m_nItemType != SEA5KG_YAML_NODE_ARRAY) {
    throw std::runtime_error(
      TAG + ": create_element_map, Element must be 'array' for " + this->get_place_in_file().get_for_log_format()
    );
  }
  yaml_place_in_file pl;
  yaml_node *pNewItem = new yaml_node(this, m_pLog, pl, SEA5KG_YAML_NODE_MAP);
  this->append_element(pNewItem);
  return pNewItem;
}

bool yaml_node::create_element_array(const std::string &sName, yaml_quotes nNameQuotes) {
  if (m_nItemType != SEA5KG_YAML_NODE_MAP) {
    throw std::runtime_error(
      TAG + ": create_element_array, Element must be 'map' for " + this->get_place_in_file().get_for_log_format()
    );
  }
  if (this->has_element(sName)) {
    return false;
  }
  yaml_place_in_file pl;
  yaml_node *pNewItem = new yaml_node(this, m_pLog, pl, SEA5KG_YAML_NODE_ARRAY);
  pNewItem->set_name(sName, nNameQuotes);
  this->set_element(sName, pNewItem);
  return true;
}

bool yaml_node::is_array() {
  return m_nItemType == SEA5KG_YAML_NODE_ARRAY;
}

int yaml_node::get_length() {
  if (m_nItemType != SEA5KG_YAML_NODE_ARRAY) {
    throw std::runtime_error(TAG + ": get_length, Element must be array for " + this->get_for_log_format());
  }
  int nCount = 0;
  for (unsigned int i = 0; i < m_vObjects.size(); i++) {
    if (!m_vObjects[i]->is_empty()) {
      nCount++;
    }
  }
  return nCount;
}

yaml_node *yaml_node::get_element(int i) {
  if (m_nItemType != SEA5KG_YAML_NODE_ARRAY) {
    throw std::runtime_error(TAG + ": get_element, Element must be array");
  }
  int nCounter = -1;
  yaml_node *pItem = YAML_NULL;
  for (unsigned int n = 0; n < m_vObjects.size(); n++) {
    if (!m_vObjects[n]->is_empty()) {
      nCounter++;
      if (nCounter == i) {
        pItem = m_vObjects[n];
        break;
      }
    }
  }
  if (pItem == YAML_NULL) {
    throw std::runtime_error(
      TAG + ": get_element(" + yaml_helpers::int_to_str(i) + "), Out of range in array for '" +
      this->get_place_in_file().get_line() + "'"
    );
  }
  return pItem;
}

yaml_node *yaml_node::find_array_element_where_has(const std::string &sKey, const std::string &sValue) {
  if (!is_array()) {
    return YAML_NULL;
  }
  for (yaml_node *pItem : m_vObjects) {
    yaml_node *pField = pItem->find_element(sKey);
    if (pField != YAML_NULL && pField->is_value() && !pField->is_null() && pField->m_sValue == sValue) {
      return pItem;
    }
  }
  return YAML_NULL;
}

bool yaml_node::append_element(yaml_node *pNode) {
  this->mark_flow_dirty(); // the collection is changed
  if (pNode->is_empty()) {
    m_vObjects.push_back(pNode); // TODO clone object
    return true;
  }
  if (m_nItemType != SEA5KG_YAML_NODE_ARRAY) {
    throw std::runtime_error(
      TAG +
      ": append_element, "
      "tring add node \n"
      "    name='" +
      pNode->get_name() +
      "'\n"
      "    type=" +
      pNode->get_node_type_as_string() +
      "\n"
      "    line=" +
      yaml_helpers::int_to_str(pNode->get_line_number()) +
      ")\n"
      " To element (must be array) \n" +
      this->get_for_log_format()
    );
  }
  pNode->m_pParent = this; // the array owns it from now on
  if (!pNode->m_b_indent_set) {
    pNode->default_indent();
  }
  m_vObjects.push_back(pNode); // TODO clone object
  return true;
}

bool yaml_node::insert_element(int i, yaml_node *pNode) {
  if (m_nItemType != SEA5KG_YAML_NODE_ARRAY) {
    throw std::runtime_error(TAG + ": insert_element, Element must be array for " + this->get_for_log_format());
  }
  this->mark_flow_dirty(); // the collection is changed
  pNode->m_pParent = this; // the array owns it from now on
  if (!pNode->m_b_indent_set) {
    pNode->default_indent();
  }
  // the place of the i-th item among the items (the lines that hold nothing are not items)
  int nCounter = 0;
  size_t n = 0;
  while (n < m_vObjects.size()) {
    if (!m_vObjects[n]->is_empty()) {
      if (nCounter == i) {
        break;
      }
      nCounter++;
    }
    n++;
  }
  if (i > nCounter) {
    return false; // beyond the end of the array
  }
  m_vObjects.insert(m_vObjects.begin() + static_cast<long>(n), pNode);
  return true;
}

bool yaml_node::append_element_value(const std::string &sValue, yaml_quotes nValueQuotes) {
  if (m_nItemType != SEA5KG_YAML_NODE_ARRAY) {
    throw std::runtime_error(TAG + ": append_element_value, Element must be array for " + this->get_for_log_format());
  }
  yaml_place_in_file pl;
  yaml_node *pNewItem = new yaml_node(this, m_pLog, pl, SEA5KG_YAML_NODE_VALUE);
  pNewItem->set_value(sValue, nValueQuotes);
  return this->append_element(pNewItem);
}

yaml_node *yaml_node::append_element_map() {
  if (m_nItemType != SEA5KG_YAML_NODE_ARRAY) {
    throw std::runtime_error(TAG + ": append_element_map, Element must be array for " + this->get_for_log_format());
  }
  yaml_place_in_file pl;
  yaml_node *pNewItem = new yaml_node(this, m_pLog, pl, SEA5KG_YAML_NODE_MAP);
  this->append_element(pNewItem);
  return pNewItem;
}

yaml_node *yaml_node::append_element_array() {
  if (m_nItemType != SEA5KG_YAML_NODE_ARRAY) {
    throw std::runtime_error(TAG + ": append_element_array, Element must be array for " + this->get_for_log_format());
  }
  yaml_place_in_file pl;
  yaml_node *pNewItem = new yaml_node(this, m_pLog, pl, SEA5KG_YAML_NODE_ARRAY);
  this->append_element(pNewItem);
  return pNewItem;
}

bool yaml_node::remove_element(int i) {
  this->mark_flow_dirty(); // the collection is changed
  if (m_nItemType != SEA5KG_YAML_NODE_ARRAY) {
    throw std::runtime_error(TAG + ": remove_element, Element must be array for " + this->get_for_log_format());
  }
  int nCounter = -1;
  yaml_node *pItem = YAML_NULL;
  for (unsigned int n = 0; n < m_vObjects.size(); n++) {
    if (!m_vObjects[n]->is_empty()) {
      nCounter++;
      if (nCounter == i) {
        pItem = m_vObjects[n];
        break;
      }
    }
  }
  if (pItem == YAML_NULL) {
    throw std::runtime_error(
      TAG + ": remove_element(" + yaml_helpers::int_to_str(i) + "), Out of range in array for '" +
      this->get_place_in_file().get_line() + "'"
    );
  }
  std::vector<yaml_node *>::iterator it;
  for (it = m_vObjects.begin(); it != m_vObjects.end(); ++it) {
    if (*it == pItem) {
      delete pItem;
      m_vObjects.erase(it);
      return true;
    }
  }
  return false;
}

bool yaml_node::is_value() {
  return m_nItemType == SEA5KG_YAML_NODE_VALUE;
}

std::string yaml_node::get_value() {
  if (m_nItemType != SEA5KG_YAML_NODE_VALUE) {
    throw std::runtime_error(TAG + ": get_value, Element must be value for " + this->get_for_log_format());
  }
  return m_sValue;
}

void yaml_node::set_value(const std::string &sValue, yaml_quotes nQuotes) {
  this->mark_flow_dirty(); // a collection in brackets that holds this node changed
  m_bBlock = false;        // the value is made by code now: it is not the block scalar of the file
  if (m_nItemType != SEA5KG_YAML_NODE_VALUE) {
    throw std::runtime_error(TAG + ": set_value, Element must be value for " + this->get_for_log_format());
  }
  if (nQuotes == SEA5KG_YAML_QUOTES_NONE && yaml_helpers::needs_quotes(sValue)) {
    // a value made by code that would be read as something else - a number, null, a boolean -
    // or that can not be written as it is (a line break in it, a sign of YAML in front):
    // double quotes
    nQuotes = SEA5KG_YAML_QUOTES_DOUBLE;
  }
  m_nValueQuotes = nQuotes;
  m_sValue = sValue;
}

void yaml_node::set_value_with_quotes(const std::string &sValue, yaml_quotes nQuotes) {
  this->mark_flow_dirty(); // a collection in brackets that holds this node changed
  m_bBlock = false;        // the value is made by code now — or the parser sets the block right after it
  if (m_nItemType != SEA5KG_YAML_NODE_VALUE) {
    throw std::runtime_error(TAG + ": set_value_with_quotes, Element must be value for " + this->get_for_log_format());
  }
  if (nQuotes == SEA5KG_YAML_QUOTES_NONE && sValue.find('\n') != std::string::npos) {
    // a plain scalar can not hold a line break: a plain scalar read over several lines of the
    // file with an empty line in it is written in double quotes
    nQuotes = SEA5KG_YAML_QUOTES_DOUBLE;
  }
  m_nValueQuotes = nQuotes;
  m_sValue = sValue;
}

void yaml_node::set_flow_from_file(const std::string &sFlowText) {
  m_bFlow = true;
  m_bFlowDirty = false;
  m_sFlowText = sFlowText;
}

void yaml_node::set_block_from_file(
  const std::string &sHeader, const std::string &sBody, const std::string &sTrailing
) {
  m_bBlock = true;
  m_sBlockHeader = sHeader;
  m_sBlockBody = sBody;
  m_sBlockTrailing = sTrailing;
}

void yaml_node::mark_flow_dirty() {
  // this node and every node it is in: the text of a collection in brackets that holds a
  // changed node does not describe it any more
  for (yaml_node *pNode = this; pNode != YAML_NULL; pNode = pNode->get_parent()) {
    pNode->m_bFlowDirty = true;
  }
}

yaml_quotes yaml_node::get_value_quotes() {
  return m_nValueQuotes;
}

std::string yaml_node::get_serialized_name() {
  std::string sRet = "";
  if (this->get_name_quotes() == SEA5KG_YAML_QUOTES_DOUBLE) {
    sRet += "\"" + escaping_string(this->get_name()) + "\"";
  } else if (this->get_name_quotes() == SEA5KG_YAML_QUOTES_SINGLE) {
    sRet += single_quoted_string(this->get_name());
  } else {
    sRet += this->get_name();
  }
  return sRet;
}

std::string yaml_node::toString(std::string sIndent) {
  std::string sRet = "";
  if (this->is_flow()) {
    // a collection in brackets, not changed by code: as it was written (the comment of the
    // line stands after it, when the node is the root)
    sRet = m_sFlowText;
    if (m_pParent == YAML_NULL && m_comment.length() > 0) {
      sRet += m_sSpacesBeforeComment + "# " + m_comment;
    }
    return sRet;
  }
  if (this->is_value()) {
    if (m_bBlock) {
      // the block scalar of the file, not changed by code: the header (with the comment of its
      // line after it), then the lines of the block as they were, then the blank lines that
      // closed the block in the file (the line break of the caller ends the last line)
      sRet = m_sBlockHeader;
      if (m_comment.length() > 0) {
        sRet += m_sSpacesBeforeComment + "# " + m_comment;
      }
      if (!m_sBlockBody.empty()) {
        sRet += "\n" + m_sBlockBody;
      }
      sRet += m_sBlockTrailing;
      return sRet;
    }
    if (m_nValueQuotes == SEA5KG_YAML_QUOTES_DOUBLE) {
      sRet = "\"" + escaping_string(m_sValue) + "\"";
    } else if (m_nValueQuotes == SEA5KG_YAML_QUOTES_SINGLE) {
      sRet = single_quoted_string(m_sValue);
    } else {
      sRet = m_sValue;
    }
    if (m_comment.length() > 0) {
      if (sRet.length() > 0) {
        sRet += m_sSpacesBeforeComment;
      }
      sRet += "# " + m_comment;
    }
  } else if (this->is_undefined()) {
    for (unsigned int i = 0; i < m_vObjects.size(); i++) {
      if (m_vObjects[i]->is_empty()) {
        sRet += "\n";
      } else {
        if (m_pLog != YAML_NULL) {
          m_pLog->warn(TAG, "Undefined element contains something else");
        }
      }
      // sRet += std::to_string(m_vObjects.size());
    }
    return sRet;
  } else if (this->is_empty()) {
    if (m_comment.length() > 0) {
      sRet += sIndent + m_sNodeDiffIndent + "# " + m_comment;
    }
    return sRet;
  } else if (this->is_array()) {
    for (unsigned int i = 0; i < m_vObjects.size(); i++) {
      yaml_node *pNode = m_vObjects[i];
      if (pNode->is_empty()) {
        // std::string sVal = pNode->toString(sIndent + pNode->get_string_node_last_indent());
        std::string sVal = pNode->toString(sIndent);
        sRet += sVal;
      } else if (pNode->is_flow()) {
        // an item that is a collection in brackets, not changed by code
        sRet += sIndent + pNode->get_string_node_last_indent() + "- " + pNode->flow_text();
        if (pNode->get_comment().length() > 0) {
          sRet += pNode->comment_spacing() + "# " + pNode->get_comment();
        }
      } else if (pNode->is_map()) {
        sRet += sIndent + pNode->get_string_node_last_indent();
        if (pNode->get_keys().empty()) {
          sRet += "- {}"; // an empty mapping
        } else {
          std::string s = pNode->toString(sIndent + pNode->get_string_node_last_indent());
          yaml::ltrim(s);
          sRet += "- " + s;
        }
      } else if (pNode->is_array()) {
        // an array inside the array ('- - 1'): its first item stands after the '-' of
        // the item, the rest on the lines after it, on the column of the first one
        sRet += sIndent + pNode->get_string_node_last_indent();
        if (pNode->get_length() == 0) {
          sRet += "- []"; // an empty array
        } else {
          std::string s = pNode->toString(sIndent + pNode->get_string_node_last_indent());
          yaml::ltrim(s);
          sRet += "- " + s;
        }
      } else {
        sRet += sIndent + pNode->get_string_node_last_indent();
        sRet += "- " + pNode->toString();
      }
      sRet += "\n";
    }
    remove_last_char_new_line(sRet);
  } else if (this->is_map()) {
    if (m_vObjects.size() > 0) {
      // sRet += "-s-" + std::to_string(m_vObjects.size()) + "--";
      for (unsigned int i = 0; i < m_vObjects.size(); i++) {
        yaml_node *pNode = m_vObjects[i];
        if (pNode->is_empty()) {
          std::string s = pNode->toString(sIndent);
          // yaml::trim(s);
          // sRet += s + " # empty";
          sRet += s;
        } else if (pNode->is_undefined()) {
          std::string s = pNode->toString();
          sRet += sIndent + pNode->get_string_node_last_indent() + pNode->get_serialized_name() + ":";
          if (pNode->has_objects()) {
            sRet += "\n" + pNode->toString();
            remove_last_char_new_line(sRet);
          }
        } else if (pNode->is_flow()) {
          // the value is a collection in brackets, not changed by code: as it was written,
          // the comment of the line after it
          sRet += sIndent + pNode->get_string_node_last_indent() + pNode->get_serialized_name() + ":" + " " +
                  pNode->flow_text();
          if (pNode->get_comment().length() > 0) {
            sRet += pNode->comment_spacing() + "# " + pNode->get_comment();
          }
        } else if (pNode->is_array() || pNode->is_map()) {
          sRet += sIndent + pNode->get_string_node_last_indent() + pNode->get_serialized_name() + ":";
          if (pNode->get_comment().length() > 0) {
            sRet += pNode->comment_spacing() + "# " + pNode->get_comment();
          }
          std::string s = pNode->toString(sIndent + pNode->get_string_node_last_indent());
          if (pNode->is_map()) {
            sRet += pNode->get_keys().empty() ? " {}" : "\n"; // an empty mapping is {}
          }
          if (pNode->is_array()) {
            sRet += pNode->get_length() == 0 ? " []" : "\n"; // an empty array is []
          }
          sRet += s;
        } else {
          std::string sVal = pNode->toString();
          std::string sVal_ = sVal;
          sVal_ = yaml::trim(sVal_);
          if (sVal_.length() > 0) {
            sVal = " " + sVal;
          }
          if (!pNode->is_block()) {
            yaml::rtrim(sVal); // the lines of a block scalar are kept to their end
          }
          sRet += sIndent + pNode->get_string_node_last_indent() + pNode->get_serialized_name() + ":" + sVal;
        }
        sRet += "\n";
      }
      remove_last_char_new_line(sRet);
    }
  } else {
    if (m_pLog != YAML_NULL) {
      m_pLog->warn(TAG, "a node of a type the writer does not know");
    }
    sRet = ""; // undefined element must be empty
  }

  if (m_pParent == YAML_NULL && !this->ends_with_block_scalar()) {
    remove_last_char_new_line(sRet);
  }
  return sRet;
}

std::string yaml_node::get_node_type_as_string() {
  if (m_nItemType == SEA5KG_YAML_NODE_UNDEFINED) {
    return "undefined";
  } else if (m_nItemType == SEA5KG_YAML_NODE_ARRAY) {
    return "array";
  } else if (m_nItemType == SEA5KG_YAML_NODE_MAP) {
    return "map";
  } else if (m_nItemType == SEA5KG_YAML_NODE_VALUE) {
    return "value";
  }
  return "unknown";
}

std::string yaml_node::get_for_log_format() {
  return m_placeInFile.get_for_log_format();
}

int yaml_node::get_node_last_indent() {
  return m_nNodeDiffIndent;
}

std::string yaml_node::get_string_node_last_indent() {
  return m_sNodeDiffIndent;
}

void yaml_node::set_node_indents(const std::vector<int> &vNodeIndents) {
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

int yaml_node::get_node_indent() {
  return m_nNodeIndent;
}

int yaml_node::get_line_number() const {
  return m_placeInFile.get_line_number();
}

void yaml_node::set_line_number(int line_number) {
  m_placeInFile.set_line_number(line_number);
}

void yaml_node::throw_error(const std::string &sError) {
  throw std::runtime_error(sError.c_str());
}

// Whether the last element of the node is a block scalar: the line breaks at the end of the
// text are its own then (the blank lines that closed its block), and the last one is not
// removed by the root
bool yaml_node::ends_with_block_scalar() {
  if (this->is_value()) {
    return m_bBlock;
  }
  if ((this->is_map() || this->is_array()) && !m_vObjects.empty()) {
    yaml_node *pLast = m_vObjects[m_vObjects.size() - 1];
    if (pLast->is_empty()) {
      return false; // the empty line after it: its own
    }
    return pLast->is_value() ? pLast->is_block() : pLast->ends_with_block_scalar();
  }
  return false;
}

void yaml_node::remove_last_char_new_line(std::string &sLine) {
  size_t nLen = sLine.length();
  if (nLen > 0 && sLine[nLen - 1] == '\n') {
    sLine = sLine.substr(0, nLen - 1);
  }
}

// The value for a double quoted scalar: every character that can not stand there as it is
// is escaped — the quote, the backslash and the control characters, the way the YAML
// specification says, and the characters YAML counts as a line or a special space
std::string yaml_node::escaping_string(const std::string &sVal) {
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
    yaml_helpers::escape_char(c, sRet);
  }
  return sRet;
}

// The value for a single quoted scalar: a quote is written twice, nothing else is escaped
std::string yaml_node::single_quoted_string(const std::string &sVal) {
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

bool yaml_node::has_content(const std::string &sVal) {
  std::string sVal_ = sVal;
  sVal_ = yaml::trim(sVal_);
  return sVal_.length() > 0;
}

bool yaml_node::has_objects() {
  return m_vObjects.size() > 0;
}

// ---------------------------------------------------------------------
// yaml_cursor

yaml_cursor::yaml_cursor(yaml_node *pCurrentNode) {
  init_instance(pCurrentNode);
}

yaml_cursor::yaml_cursor() {
  init_instance(YAML_NULL);
}

yaml_cursor::~yaml_cursor() {
  // do nothing
}

void yaml_cursor::init_instance(yaml_node *pCurrentNode) {
  m_pCurrentNode = pCurrentNode;
  m_bPending = false;
  m_pParentForNew = YAML_NULL;
  m_nIndexForNew = -1;
  TAG = "yaml_cursor";
}

yaml_cursor yaml_cursor::pending_element(yaml_node *pParent, const std::string &sName) const {
  yaml_cursor cursor;
  cursor.m_bPending = true;
  cursor.m_pParentForNew = pParent;
  cursor.m_sNameForNew = sName;
  return cursor;
}

yaml_cursor yaml_cursor::pending_item(yaml_node *pParent, int idx) const {
  yaml_cursor cursor;
  cursor.m_bPending = true;
  cursor.m_pParentForNew = pParent;
  cursor.m_nIndexForNew = idx;
  return cursor;
}

yaml_node *yaml_cursor::make_pending(bool bAsArray) {
  if (!m_bPending) {
    return m_pCurrentNode;
  }
  m_bPending = false;
  yaml_place_in_file pl;
  yaml_node *pItem =
    new yaml_node(m_pParentForNew, YAML_NULL, pl, bAsArray ? SEA5KG_YAML_NODE_ARRAY : SEA5KG_YAML_NODE_MAP);
  if (m_nIndexForNew >= 0) {
    m_pParentForNew->append_element(pItem); // a new item of the array
  } else {
    m_pParentForNew->set_element(m_sNameForNew, pItem); // a new element of the mapping
  }
  m_pCurrentNode = pItem;
  return m_pCurrentNode;
}

yaml_node *yaml_cursor::node_for_value() {
  if (!m_bPending) {
    return m_pCurrentNode;
  }
  m_bPending = false;
  yaml_place_in_file pl;
  yaml_node *pItem = new yaml_node(m_pParentForNew, YAML_NULL, pl, SEA5KG_YAML_NODE_VALUE);
  if (m_nIndexForNew >= 0) {
    m_pParentForNew->append_element(pItem); // a new item of the array
  } else {
    m_pParentForNew->set_element(m_sNameForNew, pItem); // a new element of the mapping
  }
  m_pCurrentNode = pItem;
  return m_pCurrentNode;
}

bool yaml_cursor::is_int() const {
  return m_pCurrentNode != YAML_NULL && m_pCurrentNode->is_value() && m_pCurrentNode->is_int64();
}

bool yaml_cursor::is_float() const {
  if (m_pCurrentNode == YAML_NULL || !m_pCurrentNode->is_value() || this->is_int() ||
      m_pCurrentNode->get_value_quotes() != SEA5KG_YAML_QUOTES_NONE) {
    return false;
  }
  // a number with a point or an exponent, made of digits, a sign, a point and an exponent
  std::string sValue = m_pCurrentNode->get_value();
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
  char *pEnd = YAML_NULL;
  std::strtod(sValue.c_str(), &pEnd);
  return pEnd != YAML_NULL && *pEnd == '\0';
}

bool yaml_cursor::is_bool() const {
  if (m_pCurrentNode == YAML_NULL || !m_pCurrentNode->is_value() ||
      m_pCurrentNode->get_value_quotes() != SEA5KG_YAML_QUOTES_NONE) {
    return false;
  }
  std::string sValue = yaml::toLower(m_pCurrentNode->get_value());
  return sValue == "yes" || sValue == "no" || sValue == "on" || sValue == "off" || sValue == "true" ||
         sValue == "false";
}

bool yaml_cursor::is_string() const {
  return m_pCurrentNode != YAML_NULL && m_pCurrentNode->is_value() && !m_pCurrentNode->is_null() &&
         (m_pCurrentNode->get_value_quotes() != SEA5KG_YAML_QUOTES_NONE ||
          (!this->is_int() && !this->is_float() && !this->is_bool()));
}

bool yaml_cursor::is_null() const {
  return m_pCurrentNode == YAML_NULL;
}

bool yaml_cursor::is_undefined() const {
  return m_pCurrentNode != YAML_NULL && m_pCurrentNode->is_undefined();
}

bool yaml_cursor::is_value() const {
  return m_pCurrentNode != YAML_NULL && m_pCurrentNode->is_value();
}

bool yaml_cursor::is_array() const {
  return m_pCurrentNode != YAML_NULL && m_pCurrentNode->is_array();
}

size_t yaml_cursor::size() const {
  return m_pCurrentNode != YAML_NULL && m_pCurrentNode->is_array() ? m_pCurrentNode->get_length() : 0;
}

yaml_cursor yaml_cursor::find_array_element_where_has(const std::string &sKey, const std::string &sValue) const {
  if (m_pCurrentNode == YAML_NULL) {
    return yaml_cursor();
  }
  return yaml_cursor(m_pCurrentNode->find_array_element_where_has(sKey, sValue));
}

bool yaml_cursor::is_map() const {
  return m_pCurrentNode != YAML_NULL && m_pCurrentNode->is_map();
}

std::vector<std::string> yaml_cursor::keys() const {
  return m_pCurrentNode != YAML_NULL && m_pCurrentNode->is_map() ? m_pCurrentNode->get_keys()
                                                                 : std::vector<std::string>();
}

bool yaml_cursor::has_key(const std::string &sKey) const {
  return m_pCurrentNode != YAML_NULL && m_pCurrentNode->is_map() && m_pCurrentNode->has_element(sKey);
}

// yaml_cursor &yaml_cursor::set(const std::string &sName, const std::string &sValue) {
//     return *this;
// }
//
// yaml_cursor &yaml_cursor::set(const std::string &sName, int nValue) {
//     return *this;
// }
//
// yaml_cursor &yaml_cursor::set(const std::string &sName, bool bValue) {
//     return *this;
// }
//
// yaml_cursor &yaml_cursor::remove(const std::string &sKey) {
//     return *this;
// }

std::string yaml_cursor::comment() {
  return m_pCurrentNode != YAML_NULL ? m_pCurrentNode->get_comment() : std::string("");
}

yaml_cursor &yaml_cursor::comment(const std::string &sComment) {
  if (m_pCurrentNode != YAML_NULL) {
    m_pCurrentNode->set_comment(sComment);
  }
  return *this;
}

std::string yaml_cursor::val_str() const {
  return m_pCurrentNode != YAML_NULL ? m_pCurrentNode->get_value() : std::string("");
}

yaml_cursor &yaml_cursor::val(const std::string &sValue) {
  yaml_node *pNode = this->node_for_value(); // made, when the element was not there yet
  if (pNode != YAML_NULL) {
    pNode->set_value(sValue); // a string made by code: written so that it is read back as it
  }
  return *this;
}

yaml_cursor &yaml_cursor::val(const char *sValue) {
  this->val(std::string(sValue));
  return *this;
}

// the getters take what is_int, is_float and is_bool say: a quoted text is a string, a whole
// number is an int (val_int), a number with a point or an exponent is a float (val_float,
// val_double) — each of them throws on a value of another kind

int yaml_cursor::val_int() const {
  if (m_pCurrentNode == YAML_NULL) {
    return 0;
  }
  long long nValue = 0;
  if (!m_pCurrentNode->is_value() || !m_pCurrentNode->is_int64()) {
    throw std::runtime_error(
      TAG + ": val_int, Element must be int (a plain integer) but have a string" + m_pCurrentNode->get_for_log_format()
    );
  }
  m_pCurrentNode->val_int64(nValue);
  if (nValue < -2147483648LL || nValue > 2147483647LL) {
    throw std::runtime_error(
      TAG + ": val_int, the integer does not fit in an int" + m_pCurrentNode->get_for_log_format()
    );
  }
  return static_cast<int>(nValue);
}

float yaml_cursor::val_float() const {
  if (m_pCurrentNode == YAML_NULL) {
    return 0.0f;
  }
  if (!this->is_float()) {
    throw std::runtime_error(
      TAG + ": val_float, Element must be float (a plain number with a point or an exponent) but have a string" +
      m_pCurrentNode->get_for_log_format()
    );
  }
  return std::strtof(m_pCurrentNode->get_value().c_str(), YAML_NULL);
}

double yaml_cursor::val_double() const {
  if (m_pCurrentNode == YAML_NULL) {
    return 0.0;
  }
  if (!this->is_float()) {
    throw std::runtime_error(
      TAG + ": val_double, Element must be float (a plain number with a point or an exponent) but have a string" +
      m_pCurrentNode->get_for_log_format()
    );
  }
  return std::strtod(m_pCurrentNode->get_value().c_str(), YAML_NULL);
}

yaml_cursor &yaml_cursor::val(float nValue) {
  yaml_node *pNode = this->node_for_value();
  if (pNode != YAML_NULL) {
    pNode->set_value_with_quotes(yaml_helpers::float_to_str(nValue), SEA5KG_YAML_QUOTES_NONE); // a number
  }
  return *this;
}

yaml_cursor &yaml_cursor::val(double nValue) {
  yaml_node *pNode = this->node_for_value();
  if (pNode != YAML_NULL) {
    pNode->set_value_with_quotes(yaml_helpers::double_to_str(nValue), SEA5KG_YAML_QUOTES_NONE); // a number
  }
  return *this;
}

yaml_cursor &yaml_cursor::val(int nValue) {
  yaml_node *pNode = this->node_for_value();
  if (pNode != YAML_NULL) {
    pNode->set_value_with_quotes(yaml_helpers::int_to_str(nValue), SEA5KG_YAML_QUOTES_NONE); // a number
  }
  return *this;
}

bool yaml_cursor::val_bool() const {
  if (m_pCurrentNode == YAML_NULL) {
    return false;
  }
  if (!this->is_bool()) {
    throw std::runtime_error(
      TAG + ": val_bool, Element must be bool written like 'yes', 'no', 'on', 'off', 'true', 'false'" +
      m_pCurrentNode->get_for_log_format()
    );
  }
  std::string sValue = yaml::toLower(m_pCurrentNode->get_value());
  return sValue == "yes" || sValue == "true" || sValue == "on";
}

yaml_cursor &yaml_cursor::val(bool bValue) {
  yaml_node *pNode = this->node_for_value();
  if (pNode != YAML_NULL) {
    pNode->set_value_with_quotes((bValue ? "yes" : "no"), SEA5KG_YAML_QUOTES_NONE); // a boolean
  }
  return *this;
}

std::string yaml_cursor::get_current_node_path() {
  // from the node up to the root, then the other way round
  std::vector<std::string> vParts;
  yaml_node *pNode = m_pCurrentNode;
  while (pNode != NULL && pNode->get_parent() != NULL) {
    yaml_node *pParent = pNode->get_parent();
    if (pParent->is_array()) {
      // the index of the item among the items (the lines that hold nothing are not items),
      // the way the array gives it to operator[]
      std::vector<yaml_node *> vItems = pParent->get_elements();
      int nIndex = -1;
      for (size_t i = 0; i < vItems.size(); i++) {
        if (vItems[i] == pNode) {
          nIndex = static_cast<int>(i);
          break;
        }
      }
      vParts.push_back("[" + std::to_string(nIndex) + "]");
    } else {
      vParts.push_back("/" + pNode->get_name());
    }
    pNode = pParent;
  }
  std::string sRet;
  for (int i = static_cast<int>(vParts.size()) - 1; i >= 0; i--) {
    sRet += vParts[i];
  }
  return sRet.empty() ? "" : sRet.substr(1);
}

yaml_node *yaml_cursor::node() {
  return m_pCurrentNode;
}

yaml_cursor yaml_cursor::operator[](int idx) const {
  yaml_cursor cursor = *this;
  yaml_node *pNode = cursor.make_pending(true); // the element named before is an array now
  if (pNode != YAML_NULL && pNode->is_array()) {
    if (idx >= 0 && idx < pNode->get_length()) {
      return yaml_cursor(pNode->get_element(idx));
    }
    if (idx == pNode->get_length()) {
      return this->pending_item(pNode, idx); // the next item, not there yet
    }
  }
  return yaml_cursor();
}

yaml_cursor yaml_cursor::operator[](const std::string &sName) const {
  yaml_cursor cursor = *this;
  yaml_node *pNode = cursor.make_pending(false); // the element named before is a mapping now
  if (pNode != YAML_NULL && (pNode->is_map() || pNode->is_undefined()) && !pNode->is_empty()) {
    if (pNode->is_map() && pNode->has_element(sName)) {
      return yaml_cursor(pNode->get_element(sName));
    }
    return this->pending_element(pNode, sName); // not there yet
  }
  return yaml_cursor();
}

yaml_cursor yaml_cursor::operator[](const char *pName) const {
  return (*this)[std::string(pName)];
}

yaml_cursor &yaml_cursor::operator=(const char *sVal) {
  return this->val(std::string(sVal));
}

yaml_cursor &yaml_cursor::operator=(const std::string &sVal) {
  return this->val(sVal);
}

yaml_cursor &yaml_cursor::operator=(const int &nVal) {
  return this->val(nVal);
}

yaml_cursor &yaml_cursor::operator=(const bool &bVal) {
  return this->val(bVal);
}

// ---------------------------------------------------------------------
// yaml

yaml::yaml() {
  m_pRoot = new yaml_node(YAML_NULL, this, yaml_place_in_file(), SEA5KG_YAML_NODE_MAP);
  TAG = "yaml";
  m_pLog = YAML_NULL;
  m_bStartMarker = false;
  m_bEndMarker = false;
}

yaml::~yaml() {
  delete m_pRoot;
}

void yaml::set_logger(yaml_logger *pLog) {
  m_pLog = pLog;
}

void yaml::clear() {
  delete m_pRoot;
  m_pRoot = new yaml_node(YAML_NULL, this, yaml_place_in_file(), SEA5KG_YAML_NODE_MAP);
  m_bStartMarker = false;
  m_bEndMarker = false;
}

bool yaml::load_from_file(const std::string &sFileName, std::string &sError) {
  std::string sTextContent;
  if (!yaml::readTextFile(sFileName, sTextContent, sError)) {
    return false;
  }
  return parse(sFileName, sTextContent, sError);
}

std::string yaml::documentText() {
  std::string sRet;
  if (m_pRoot->is_array() && m_pRoot->get_length() == 0) {
    sRet = "[]\n";
  } else if (m_pRoot->is_map() && m_pRoot->get_keys().empty() && m_pRoot->get_place_in_file().get_line() == "{}") {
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

bool yaml::save_to_file(const std::string &sFileName, std::string &sError) {
  std::string sBuffer = this->documentText();
  if (!yaml::writeFile(sFileName, sBuffer)) {
    sError = "Could not save to file";
    return false;
  }
  return true;
}

// ---------------------------------------------------------------------

bool yaml::load_from_string(const std::string &sBufferName, const std::string &sBuffer, std::string &sError) {
  return parse(sBufferName, sBuffer, sError);
}

bool yaml::save_to_string(std::string &sBuffer, std::string &sError) {
  sBuffer = this->documentText();
  return true;
}

yaml_node *yaml::get_root() {
  return m_pRoot;
}

yaml_cursor yaml::get_cursor() const {
  return yaml_cursor(m_pRoot);
}

yaml_cursor yaml::find_array_element_where_has(const std::string &sKey, const std::string &sValue) const {
  return this->get_cursor().find_array_element_where_has(sKey, sValue);
}

yaml_cursor yaml::operator[](int idx) const {
  return this->get_cursor()[idx];
}

yaml_cursor yaml::operator[](const std::string &sName) const {
  return this->get_cursor()[sName];
}

bool yaml::readTextFile(const std::string &sFilename, std::string &sOutputContent, std::string &sError) {
  std::ifstream file_(sFilename.c_str());
  if (!file_) {
    sError = "FAILED could not open file to read " + sFilename;
    return false;
  }

  sOutputContent = std::string((std::istreambuf_iterator<char>(file_)), std::istreambuf_iterator<char>());

  return true;
}

bool yaml::writeFile(const std::string &sFilename, const std::string &sContent) {

  // std::ofstream f(sFilename, std::ifstream::in);
  std::ofstream file_(sFilename.c_str(), std::ios::out);
  if (!file_) {
    return false;
  }
  file_ << sContent << std::endl;
  file_.close();
  return true;
}

std::string &yaml::ltrim(std::string &str, const std::string &chars) {
  str.erase(0, str.find_first_not_of(chars));
  return str;
}

std::string &yaml::rtrim(std::string &str, const std::string &chars) {
  str.erase(str.find_last_not_of(chars) + 1);
  return str;
}

std::string &yaml::trim(std::string &str, const std::string &chars) {
  return yaml::ltrim(yaml::rtrim(str, chars), chars);
}

std::string yaml::toLower(const std::string &str) {
  // will worked only with latin
  std::string sRet = str;
  std::transform(sRet.begin(), sRet.end(), sRet.begin(), ::tolower);
  return sRet;
}

// The library prints nothing unless a logger is set (set_logger): its messages go to the
// logger only. A problem of a file is said in sError, with the number of the line

void yaml::err(const std::string &TAG, const std::string &sMessage) {
  if (m_pLog) {
    m_pLog->err(TAG, sMessage);
  }
}

void yaml::throw_err(const std::string &TAG, const std::string &sMessage) {
  if (m_pLog) {
    m_pLog->throw_err(TAG, sMessage);
    return;
  }
  throw std::runtime_error(TAG + " [critical_error] : " + sMessage);
}

void yaml::warn(const std::string &TAG, const std::string &sMessage) {
  if (m_pLog) {
    m_pLog->warn(TAG, sMessage);
  }
}

void yaml::info(const std::string &TAG, const std::string &sMessage) {
  if (m_pLog) {
    m_pLog->info(TAG, sMessage);
  }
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
struct yaml_source_line {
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
  bool bFlow; // the value on the line is a collection in brackets: sValue is its text, from the bracket to its pair
              // (maybe over several lines)

  yaml_source_line()
      : nLine(0), nIndent(0), bEmpty(true), bExplicitKey(false), bExplicitValue(false), nContentColumn(0),
        bHasKey(false), bHasValue(false), bFlow(false), bBlock(false) {
  }

  // the value on the line is a block scalar ('|', '>'): sValue is the value, sBlockHeader and
  // sBlockBody the way it was written
  bool bBlock;
  std::string sBlockHeader;
  std::string sBlockBody;
  std::string sBlockTrailing; // the blank lines that closed the block in the file, as they were

  // the line holds a value: a scalar, or a collection in brackets
  bool hasValue() const {
    return bHasValue;
  }
};

// A collection in brackets (issues #17, #44): '["6379"]', '{a: 1}', '[a, {b: 1}]', with the
// scalars plain, in single and in double quotes, and a mapping of one pair inside an array
// ('[a: 1, b: 2]'). It may go over several lines of the file (PyYAML wraps a long one): a
// line break is a space outside the scalars and inside a plain one, and a comment may stand
// between the elements. The text is taken apart from the bracket to its pair. pParent is NULL
// when the text is only checked (the reader does it, to name the line of an error); else the
// collection becomes an array (a mapping) with its elements, as the node pParent
class yaml_flow_parser {
public:
  yaml_flow_parser(
    const std::string &sText, yaml_node *pParent, yaml_logger *pLog, const yaml_place_in_file &placeInFile
  )
      : m_sText(sText), m_nPos(0), m_pParent(pParent), m_pLog(pLog), m_placeInFile(placeInFile) {
  }

  // The collection from the first character; false and sWhat when the text is not one
  bool parse(std::string &sWhat) {
    return this->parseCollection(m_pParent, sWhat);
  }

  // the position just after the collection
  size_t pos() const {
    return m_nPos;
  }

private:
  void skipSpaces() {
    while (m_nPos < m_sText.length() &&
           (m_sText[m_nPos] == ' ' || m_sText[m_nPos] == '\t' || m_sText[m_nPos] == '\n' || m_sText[m_nPos] == '\r')) {
      m_nPos++;
    }
  }

  // The spaces, the line breaks and the comments between the elements: a '#' begins a comment
  // when a space or a line break stands before it (else it is a part of a plain scalar)
  void skipSpacesAndComments() {
    for (;;) {
      size_t nBefore = m_nPos;
      this->skipSpaces();
      bool bAfterSpace = m_nPos > nBefore || m_nPos == 0 || m_sText[m_nPos - 1] == '\n';
      if (!bAfterSpace || m_nPos >= m_sText.length() || m_sText[m_nPos] != '#') {
        return;
      }
      while (m_nPos < m_sText.length() && m_sText[m_nPos] != '\n') {
        m_nPos++; // the comment goes to the end of the line
      }
    }
  }

  bool isFlowIndicator(char c) const {
    return c == ',' || c == '[' || c == ']' || c == '{' || c == '}';
  }

  // A plain scalar over several lines of the file is one line: the line breaks are spaces
  static std::string foldPlain(const std::string &sValue) {
    std::string sRet;
    size_t n = 0;
    while (n < sValue.length()) {
      unsigned char c = static_cast<unsigned char>(sValue[n]);
      if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
        n++;
        continue;
      }
      if (!sRet.empty()) {
        sRet += " ";
      }
      while (n < sValue.length()) {
        unsigned char d = static_cast<unsigned char>(sValue[n]);
        if (d == ' ' || d == '\t' || d == '\n' || d == '\r') {
          break;
        }
        sRet += sValue[n];
        n++;
      }
    }
    return sRet;
  }

  // A new node of the collection in brackets, on the line of it (so it is not a node made by
  // code: the way it was written is kept)
  yaml_node *newNode(yaml_node *pParent, yaml_node_type nType) const {
    return new yaml_node(pParent, m_pLog, m_placeInFile, nType);
  }

  // The element of an array is attached to it
  void attachItem(yaml_node *pArray, yaml_node *pItem) const {
    pArray->append_element(pItem);
  }

  // The value of a key is attached to the mapping, with the name and the quotes of the key
  void attachValue(yaml_node *pMap, const std::string &sKey, yaml_quotes nKeyQuotes, yaml_node *pValue) const {
    pValue->set_name(sKey, nKeyQuotes);
    pMap->set_element(sKey, pValue);
  }

  // '[' … ']' makes pNode an array, '{' … '}' a mapping, with the elements between the
  // brackets (NULL: the text is only checked). What stands between the brackets of the whole
  // text is kept on the node (from the first character to the closing bracket)
  bool parseCollection(yaml_node *pNode, std::string &sWhat) {
    size_t nStart = m_nPos;
    char cOpen = m_sText[m_nPos];
    char cClose = (cOpen == '[') ? ']' : '}';
    m_nPos++;
    if (pNode != YAML_NULL) {
      if (cOpen == '[') {
        pNode->do_array();
      } else {
        pNode->do_map();
      }
    }
    this->skipSpacesAndComments();
    if (m_nPos < m_sText.length() && m_sText[m_nPos] == cClose) {
      m_nPos++; // nothing between the brackets: an array (a mapping) without elements
      return this->nodeRead(pNode, nStart);
    }
    std::vector<std::string> vKeys; // the keys read so far: a key twice is an error
    for (;;) {
      this->skipSpacesAndComments();
      if (m_nPos >= m_sText.length()) {
        sWhat = std::string("a collection in brackets is not closed: '") + cClose + "' is missing";
        return false;
      }
      if (m_sText[m_nPos] == cClose) {
        m_nPos++; // the comma before the closing bracket: the last element is the one before
        break;
      }
      bool bOk = (cOpen == '[') ? this->parseEntry(pNode, sWhat) : this->parsePair(pNode, vKeys, sWhat);
      if (!bOk) {
        return false;
      }
      this->skipSpacesAndComments();
      if (m_nPos >= m_sText.length()) {
        sWhat = std::string("a collection in brackets is not closed: '") + cClose + "' is missing";
        return false;
      }
      char c = m_sText[m_nPos];
      if (c == ',') {
        m_nPos++; // the next element (a comma before the closing bracket is allowed too)
        continue;
      }
      if (c == cClose) {
        m_nPos++;
        break;
      }
      sWhat = std::string("expected ',' or '") + cClose + "' in the collection in brackets, but found '" + c + "'";
      return false;
    }
    return this->nodeRead(pNode, nStart);
  }

  bool nodeRead(yaml_node *pNode, size_t nStart) {
    if (pNode != YAML_NULL) {
      pNode->set_flow_from_file(m_sText.substr(nStart, m_nPos - nStart));
    }
    return true;
  }

  // An element of an array: a scalar, a collection — or 'key: value', a mapping of one pair
  bool parseEntry(yaml_node *pArray, std::string &sWhat) {
    char c = m_sText[m_nPos];
    if (c == '[' || c == '{') {
      yaml_node *pItem = this->newNode(pArray, SEA5KG_YAML_NODE_UNDEFINED);
      if (pArray != YAML_NULL) {
        this->attachItem(pArray, pItem);
      }
      return this->parseCollection(pItem, sWhat);
    }
    std::string sValue;
    yaml_quotes nQuotes = SEA5KG_YAML_QUOTES_NONE;
    if (!this->parseScalar(sValue, nQuotes, sWhat)) {
      return false;
    }
    this->skipSpaces();
    if (m_nPos < m_sText.length() && m_sText[m_nPos] == ':' &&
        (m_nPos + 1 >= m_sText.length() || m_sText[m_nPos + 1] == ' ' || m_sText[m_nPos + 1] == '\n' ||
         m_sText[m_nPos + 1] == '\t' || isFlowIndicator(m_sText[m_nPos + 1]))) {
      // 'key: value': the element is a mapping of one pair
      m_nPos++;
      yaml_node *pItem = YAML_NULL;
      if (pArray != YAML_NULL) {
        pItem = this->newNode(pArray, SEA5KG_YAML_NODE_UNDEFINED);
        this->attachItem(pArray, pItem);
        pItem->do_map();
      }
      return this->parsePairValue(pItem, sValue, nQuotes, sWhat);
    }
    if (pArray != YAML_NULL) {
      yaml_node *pItem = this->newNode(pArray, SEA5KG_YAML_NODE_VALUE);
      this->attachItem(pArray, pItem);
      pItem->set_value_with_quotes(sValue, nQuotes);
    }
    return true;
  }

  // 'key: value' of a mapping in brackets: the key is a scalar (a collection as a key is not
  // read), the value is a scalar, a collection, or nothing (null)
  bool parsePair(yaml_node *pMap, std::vector<std::string> &vKeys, std::string &sWhat) {
    char c = m_sText[m_nPos];
    if (c == '[' || c == '{') {
      sWhat = "a key of a mapping in brackets must be a scalar, not a collection";
      return false;
    }
    std::string sKey;
    yaml_quotes nQuotes = SEA5KG_YAML_QUOTES_NONE;
    if (!this->parseScalar(sKey, nQuotes, sWhat)) {
      return false;
    }
    if (std::find(vKeys.begin(), vKeys.end(), sKey) != vKeys.end()) {
      sWhat = "the key '" + sKey + "' is already there in the mapping in brackets";
      return false;
    }
    vKeys.push_back(sKey);
    this->skipSpaces();
    if (m_nPos >= m_sText.length() || m_sText[m_nPos] != ':') {
      sWhat = "expected ': value' in the mapping in brackets";
      return false;
    }
    m_nPos++;
    return this->parsePairValue(pMap, sKey, nQuotes, sWhat);
  }

  // What stands after 'key:' — the value is attached to pMap (NULL: only checked)
  bool parsePairValue(yaml_node *pMap, const std::string &sKey, yaml_quotes nKeyQuotes, std::string &sWhat) {
    this->skipSpacesAndComments();
    if (m_nPos < m_sText.length() && (m_sText[m_nPos] == '[' || m_sText[m_nPos] == '{')) {
      yaml_node *pValue = YAML_NULL;
      if (pMap != YAML_NULL) {
        pValue = this->newNode(pMap, SEA5KG_YAML_NODE_UNDEFINED);
        this->attachValue(pMap, sKey, nKeyQuotes, pValue);
      }
      return this->parseCollection(pValue, sWhat);
    }
    // nothing before the comma or the closing bracket: a scalar that says nothing
    if (m_nPos >= m_sText.length() || m_sText[m_nPos] == ',' || m_sText[m_nPos] == '}') {
      if (pMap != YAML_NULL) {
        yaml_node *pValue = this->newNode(pMap, SEA5KG_YAML_NODE_VALUE);
        this->attachValue(pMap, sKey, nKeyQuotes, pValue);
        pValue->set_value_with_quotes("", SEA5KG_YAML_QUOTES_NONE);
      }
      return true;
    }
    std::string sValue;
    yaml_quotes nQuotes = SEA5KG_YAML_QUOTES_NONE;
    if (!this->parseScalar(sValue, nQuotes, sWhat)) {
      return false;
    }
    if (pMap != YAML_NULL) {
      yaml_node *pValue = this->newNode(pMap, SEA5KG_YAML_NODE_VALUE);
      this->attachValue(pMap, sKey, nKeyQuotes, pValue);
      pValue->set_value_with_quotes(sValue, nQuotes);
    }
    return true;
  }

  // A scalar of a collection in brackets: in double quotes (with the escapes), in single
  // quotes (with '' for a quote) — both may go over several lines, a line break in them is a
  // space — or plain: up to a comma, a bracket, ': ' or ' #'; over several lines it is one line
  bool parseScalar(std::string &sValue, yaml_quotes &nQuotes, std::string &sWhat) {
    char c = m_sText[m_nPos];
    if (c == '"' || c == '\'') {
      size_t nEnd = m_nPos + 1;
      bool bClosed = false;
      while (nEnd < m_sText.length()) {
        char d = m_sText[nEnd];
        if (c == '"' && d == '\\' && nEnd + 1 < m_sText.length()) {
          nEnd += 2; // an escape: the next character belongs to it
          continue;
        }
        if (c == '\'' && d == '\'' && nEnd + 1 < m_sText.length() && m_sText[nEnd + 1] == '\'') {
          nEnd += 2; // '' is a quote inside the single quotes
          continue;
        }
        nEnd++;
        if (d == c) {
          bClosed = true;
          break;
        }
      }
      if (!bClosed) {
        sWhat = (c == '"') ? "a double quoted scalar in the collection in brackets is not closed"
                           : "a single quoted scalar in the collection in brackets is not closed";
        return false;
      }
      std::string sRaw = m_sText.substr(m_nPos, nEnd - m_nPos);
      std::string sDecodeError;
      if (c == '"') {
        if (!yaml_helpers::decode_double_quoted(sRaw, sValue, sDecodeError)) {
          sWhat = sDecodeError;
          return false;
        }
        nQuotes = SEA5KG_YAML_QUOTES_DOUBLE;
      } else {
        sValue = yaml_helpers::decode_single_quoted(sRaw);
        nQuotes = SEA5KG_YAML_QUOTES_SINGLE;
      }
      m_nPos = nEnd;
      return true;
    }
    if (isFlowIndicator(c)) {
      // nothing: a scalar that says nothing (between commas, or before a closing bracket)
      sValue = "";
      nQuotes = SEA5KG_YAML_QUOTES_NONE;
      return true;
    }
    size_t nEnd = m_nPos;
    while (nEnd < m_sText.length()) {
      char d = m_sText[nEnd];
      if (isFlowIndicator(d)) {
        break;
      }
      if (d == ':' && (nEnd + 1 >= m_sText.length() || m_sText[nEnd + 1] == ' ' || m_sText[nEnd + 1] == '\n' ||
                       m_sText[nEnd + 1] == '\t' || isFlowIndicator(m_sText[nEnd + 1]))) {
        break; // the ':' after a key
      }
      if (d == '#' && nEnd > m_nPos &&
          (m_sText[nEnd - 1] == ' ' || m_sText[nEnd - 1] == '\n' || m_sText[nEnd - 1] == '\t')) {
        break; // a comment begins here
      }
      nEnd++;
    }
    sValue = foldPlain(m_sText.substr(m_nPos, nEnd - m_nPos));
    nQuotes = SEA5KG_YAML_QUOTES_NONE;
    m_nPos = nEnd;
    return true;
  }

  std::string m_sText;
  size_t m_nPos;
  yaml_node *m_pParent;
  yaml_logger *m_pLog;
  yaml_place_in_file m_placeInFile;
};

// Reads the lines of the file one by one
class yaml_lines_reader {
public:
  yaml_lines_reader(const std::vector<std::string> &vLines)
      : m_vLines(vLines), m_nPos(0), m_bContentSeen(false), m_bStartMarker(false), m_bEndMarker(false),
        m_nBaseIndent(0) {
  }

  // The next line; false when there are no more (then sError says why, when it is an error)
  bool next(yaml_source_line &line, std::string &sError) {
    while (m_nPos < m_vLines.size()) {
      line = yaml_source_line();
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
      yaml::rtrim(sContent); // the spaces and the tabs at the end: a line of them is empty
      if (sContent.empty()) {
        line.bEmpty = true;
        return true;
      }
      if (sContent[0] == '\t') {
        sError = "line " + yaml_helpers::int_to_str(line.nLine + 1) + ": a tab may not be used for indentation";
        return false;
      }
      if (sContent[0] == '#') {
        line.bEmpty = true;
        std::string sComment = sContent.substr(1);
        line.sComment = yaml::trim(sComment);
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
          sError =
            "line " + yaml_helpers::int_to_str(line.nLine + 1) + ": a second document in the file is not supported";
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
          sError = "line " + yaml_helpers::int_to_str(line.nLine + 1) +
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
        if (m_sRest[0] == '[' || m_sRest[0] == '{') {
          sError = "line " + yaml_helpers::int_to_str(line.nLine + 1) +
                   ": a collection in brackets as a key ('? [a, b]') is not read: the key has to be a scalar";
          return false;
        }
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
      // a collection in brackets as the root of the document (or as an item of an array): the
      // colons inside it are not the colons of keys
      if (m_sRest[0] == '[' || m_sRest[0] == '{') {
        return this->readValuePart(line, sError);
      }
      // a plain line: 'key: value' — the colon is followed by a space or ends the
      // line — or a scalar (a comment ends it: ' #')
      for (size_t j = 0; j < m_sRest.length(); j++) {
        char c = m_sRest[j];
        if (c == ':' && (j + 1 == m_sRest.length() || m_sRest[j + 1] == ' ' || m_sRest[j + 1] == '\t')) {
          line.sKey = m_sRest.substr(0, j);
          yaml::rtrim(line.sKey);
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
  bool skipSpacesAndComment(yaml_source_line &line, std::string &sError) {
    this->skipSpaces();
    if (m_sRest.empty()) {
      return true;
    }
    if (m_sRest[0] != '#') {
      sError = "line " + yaml_helpers::int_to_str(line.nLine + 1) + ": a text stands after a quoted scalar";
      return false;
    }
    std::string sComment = m_sRest.substr(1);
    line.sComment = yaml::trim(sComment);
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
        if (cQuote == '"' && !yaml_helpers::decode_double_quoted(sRaw, sValue, sDecodeError)) {
          sError = "line " + yaml_helpers::int_to_str(nLine + 1) + ": " + sDecodeError;
          return false;
        }
        return true;
      }
      // the scalar goes over the next line of the file
      if (m_nPos >= m_vLines.size()) {
        sError = "line " + yaml_helpers::int_to_str(nLine + 1) + ": the quoted scalar is not closed";
        return false;
      }
      m_sRest = m_vLines[m_nPos];
      this->stripCr(m_sRest);
      yaml::rtrim(m_sRest);
      m_nPos++;
      sRaw += "\n";
    }
  }

  // The value of the line: what stands after 'key:' (or after '-' or ':'): a scalar —
  // plain, quoted, maybe over several lines — or nothing; and the comment of the line
  // A block scalar (issue #6): '|' keeps the line breaks of the block, '>' folds them into
  // spaces; '-' / '+' after it is the chomping (without it one line break is kept at the end),
  // a digit is the indentation of the block. The lines of the block are the lines after this
  // one that are at least as deep as the indentation (guessed from the first line of the block
  // when the digit is not there) — it must be deeper than the line of the key; blank lines are
  // a part of the block. line.sValue is the value; the header and the lines of the block are
  // kept as they were written, to write them back that way
  bool readBlockScalar(yaml_source_line &line, std::string &sError) {
    std::string sHeader = m_sRest.substr(0, m_sRest.find_first_of(" \t"));
    char cStyle = sHeader[0];
    char cChomping = ' ';     // ' ': one line break at the end (clip); '-': none; '+': all of them
    int nIndentIndicator = 0; // 0: guessed from the first line of the block
    for (size_t n = 1; n < sHeader.length(); n++) {
      char c = sHeader[n];
      if ((c == '-' || c == '+') && cChomping == ' ') {
        cChomping = c;
      } else if (c >= '1' && c <= '9' && nIndentIndicator == 0) {
        nIndentIndicator = c - '0';
      } else {
        sError = "line " + yaml_helpers::int_to_str(line.nLine + 1) + ": '" + sHeader +
                 "' is not a block scalar header (expected '|' or '>', '-' or '+', a digit)";
        return false;
      }
    }
    m_sRest = m_sRest.substr(sHeader.length());
    // a comment may stand after the header — nothing else
    size_t nSpaces = 0;
    while (nSpaces < m_sRest.length() && (m_sRest[nSpaces] == ' ' || m_sRest[nSpaces] == '\t')) {
      nSpaces++;
    }
    if (nSpaces < m_sRest.length()) {
      if (m_sRest[nSpaces] != '#') {
        sError =
          "line " + yaml_helpers::int_to_str(line.nLine + 1) + ": a text stands after the header of a block scalar";
        return false;
      }
      std::string sComment = m_sRest.substr(nSpaces + 1);
      line.sComment = yaml::trim(sComment);
      line.sSpacesBeforeComment = m_sRest.substr(0, nSpaces);
    }
    m_sRest = "";
    // the lines of the block
    int nBlockIndent = nIndentIndicator > 0 ? line.nIndent + nIndentIndicator : -1;
    std::vector<std::string> vLines;
    size_t nLook = m_nPos;
    while (nLook < m_vLines.size()) {
      std::string sNext = m_vLines[nLook];
      this->stripCr(sNext);
      size_t nSpaces = 0;
      while (nSpaces < sNext.length() && sNext[nSpaces] == ' ') {
        nSpaces++;
      }
      bool bBlank = nSpaces == sNext.length();
      if (nBlockIndent < 0) {
        if (bBlank) {
          vLines.push_back(sNext); // a blank line before the first line of the block
          nLook++;
          continue;
        }
        nBlockIndent = static_cast<int>(nSpaces); // the indentation of the block
        if (nBlockIndent <= line.nIndent) {
          break; // the line is not a part of the block: the block is empty
        }
        vLines.push_back(sNext);
        nLook++;
        continue;
      }
      if (bBlank || static_cast<int>(nSpaces) >= nBlockIndent) {
        vLines.push_back(sNext);
        nLook++;
        continue;
      }
      break;
    }
    m_nPos = nLook;
    // the lines without the indentation of the block (a line of spaces only keeps the spaces
    // beyond it, the way PyYAML reads it; nothing remains of a shorter one)
    std::vector<std::string> vContent;
    for (size_t i = 0; i < vLines.size(); i++) {
      if (static_cast<int>(vLines[i].length()) <= nBlockIndent) {
        vContent.push_back("");
      } else {
        vContent.push_back(vLines[i].substr(nBlockIndent));
      }
    }
    // the trailing blank lines are not a part of the value: the chomping says what is kept
    size_t nBody = vContent.size();
    while (nBody > 0 && vContent[nBody - 1].empty()) {
      nBody--;
    }
    size_t nTrailing = vContent.size() - nBody;
    std::string sValue;
    if (cStyle == '|') {
      for (size_t i = 0; i < nBody; i++) {
        sValue += vContent[i];
        if (i + 1 < nBody) {
          sValue += "\n";
        }
      }
    } else {
      // folded: the line break between two lines of the block is a space — except next to a
      // blank line (a line break) or next to a more indented line (kept), and the breaks
      // before the first line are kept
      size_t nPendingEmpty = 0;
      bool bHaveContent = false;
      bool bPrevMoreIndented = false;
      for (size_t i = 0; i < nBody; i++) {
        const std::string &sLine = vContent[i];
        if (sLine.empty()) {
          nPendingEmpty++;
          continue;
        }
        bool bMoreIndented = sLine[0] == ' ' || sLine[0] == '\t';
        if (!bHaveContent || nPendingEmpty > 0) {
          sValue += std::string(nPendingEmpty, '\n');
        } else if (bMoreIndented || bPrevMoreIndented) {
          sValue += "\n";
        } else {
          sValue += " ";
        }
        sValue += sLine;
        nPendingEmpty = 0;
        bPrevMoreIndented = bMoreIndented;
        bHaveContent = true;
      }
    }
    // the end of the block: the chomping
    if (nBody > 0) {
      if (cChomping == '-') {
        // nothing: no line break at the end
      } else if (cChomping == '+') {
        sValue += "\n" + std::string(nTrailing, '\n');
      } else {
        sValue += "\n";
      }
    } else if (cChomping == '+') {
      sValue += std::string(nTrailing, '\n'); // only blank lines: their breaks are kept
    }
    // the lines of the block without the blank lines that closed it (they are kept apart: they
    // are written back as they were, after the block)
    std::string sBody;
    for (size_t i = 0; i < nBody; i++) {
      sBody += (i > 0 ? "\n" : "") + vLines[i];
    }
    std::string sTrailing; // every line of it begins with its line break: '' is no line
    for (size_t i = nBody; i < vLines.size(); i++) {
      sTrailing += "\n" + vLines[i];
    }
    line.sValue = sValue;
    line.bHasValue = true;
    line.bBlock = true;
    line.sBlockHeader = sHeader;
    line.sBlockBody = sBody;
    line.sBlockTrailing = sTrailing;
    return true;
  }

  bool readValuePart(yaml_source_line &line, std::string &sError) {
    if (m_sRest.empty()) {
      return true;
    }
    if (m_sRest[0] == '#') {
      std::string sComment = m_sRest.substr(1);
      line.sComment = yaml::trim(sComment);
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
      // a collection in brackets ('["6379"]', '{a: 1}'), maybe over several lines of the file
      // (PyYAML wraps a long one): from the bracket to its pair; the tree builder takes it
      // apart. Here it is checked, to name the line of an error: while the brackets do not
      // close, the next line of the file is a part of the collection
      std::string sFlow = m_sRest;
      std::string sWhat;
      size_t nEnd = 0;
      for (;;) {
        yaml_flow_parser parser(sFlow, YAML_NULL, YAML_NULL, yaml_place_in_file());
        if (parser.parse(sWhat)) {
          nEnd = parser.pos();
          break;
        }
        if (m_nPos >= m_vLines.size()) {
          sError = "line " + yaml_helpers::int_to_str(line.nLine + 1) + ": " + sWhat;
          return false;
        }
        sFlow += "\n";
        std::string sNext = m_vLines[m_nPos];
        this->stripCr(sNext);
        yaml::rtrim(sNext);
        sFlow += sNext;
        m_nPos++;
      }
      line.sValue = sFlow.substr(0, nEnd);
      line.bHasValue = true;
      line.bFlow = true;
      m_sRest = sFlow.substr(nEnd); // what stands after the collection, on its last line
      return this->skipSpacesAndComment(line, sError);
    }
    if (m_sRest[0] == '|' || m_sRest[0] == '>') {
      return this->readBlockScalar(line, sError);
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
      line.sComment = yaml::trim(sComment);
      size_t nSpacesStart = nComment; // the spaces (or tabs) between the text and '#'
      while (nSpacesStart > 0 && (sValue[nSpacesStart - 1] == ' ' || sValue[nSpacesStart - 1] == '\t')) {
        nSpacesStart--;
      }
      line.sSpacesBeforeComment = sValue.substr(nSpacesStart, nComment - nSpacesStart);
      sValue = sValue.substr(0, nComment);
      yaml::rtrim(sValue);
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
        yaml::trim(sNext);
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
      yaml::rtrim(sNext);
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
      sValue += yaml::trim(sNext);
      m_nPos = nLook + 1;
    }
    line.sValue = sValue;
    line.bHasValue = true;
    return true;
  }
};

// Builds the tree from the lines of the file
class yaml_tree_builder {
public:
  yaml_tree_builder(yaml *pYaml, const std::string &sFileName, const std::vector<yaml_source_line> &vLines)
      : m_pYaml(pYaml), m_sFileName(sFileName), m_vLines(vLines), m_nPos(0) {
  }

  // pRoot is a fresh undefined node: it becomes what the document is — a mapping, an
  // array or a scalar; an empty file is an empty mapping
  bool build(yaml_node *pRoot, std::string &sError) {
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
      const yaml_source_line &line = m_vLines[m_nPos];
      if (!line.vDashes.empty()) {
        pRoot->do_array();
        if (!this->parseArray(pRoot, 0, vRoot, nRootIndent)) {
          sError = m_sError;
          return false;
        }
      } else if (line.bHasKey) {
        pRoot->do_map();
        if (!this->parseMapping(pRoot, nRootIndent, vRoot)) {
          sError = m_sError;
          return false;
        }
      } else if (line.bExplicitValue) {
        this->fail(line, "': value' stands without '? key' before it");
        sError = m_sError;
        return false;
      } else if (line.hasValue()) {
        pRoot->set_place_in_file(this->place(line)); // the root knows how it was written: '[]', '{}', '123'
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
    if (pRoot->is_undefined()) {
      pRoot->do_map(); // nothing in the file
    }
    sError = m_sError;
    return true;
  }

private:
  yaml *m_pYaml;
  std::string m_sFileName;
  const std::vector<yaml_source_line> &m_vLines;
  size_t m_nPos;                            // the next line to build in
  std::vector<yaml_source_line> m_vPending; // empty lines waiting for the line after them
  std::string m_sError;

  yaml_place_in_file place(const yaml_source_line &line) const {
    return yaml_place_in_file(m_sFileName, line.nLine, line.sText);
  }

  void fail(const yaml_source_line &line, const std::string &sWhat) {
    if (m_sError.empty()) {
      m_sError = "line " + yaml_helpers::int_to_str(line.nLine + 1) + ": " + sWhat;
    }
  }

  // the stack of the indents of a level that is nDiff columns deeper
  static std::vector<int> deeper(const std::vector<int> &vIndents, int nDiff) {
    std::vector<int> vRet = vIndents;
    vRet.push_back(nDiff);
    return vRet;
  }

  // The scalar of the line (it has one) as the value of pNode
  // The value the line holds becomes the value of pNode (a fresh undefined node): a scalar,
  // or a collection in brackets — an array (a mapping) with its elements, which keeps the text
  // of the collection to be written back the way it was (it was checked by the reader)
  void applyScalar(yaml_node *pNode, const yaml_source_line &line) {
    if (line.bFlow) {
      std::string sWhat;
      yaml_flow_parser parser(line.sValue, pNode, m_pYaml, this->place(line));
      parser.parse(sWhat);
      this->commentFromLine(pNode, line);
      return;
    }
    pNode->do_value();
    this->setScalar(pNode, line);
  }

  // The comment of the line on the node, with the spaces that stood before its '#': the
  // line is written back the way it was
  void commentFromLine(yaml_node *pNode, const yaml_source_line &line) {
    pNode->set_comment(line.sComment);
    if (!line.sSpacesBeforeComment.empty()) {
      pNode->set_comment_spacing(line.sSpacesBeforeComment);
    }
  }

  void setScalar(yaml_node *pNode, const yaml_source_line &line) {
    if (line.bBlock) {
      pNode->set_value_with_quotes(line.sValue, SEA5KG_YAML_QUOTES_NONE);
      pNode->set_block_from_file(line.sBlockHeader, line.sBlockBody, line.sBlockTrailing); // to write it back as it was
      this->commentFromLine(pNode, line);
      return;
    }
    std::string sValue = line.sValue;
    yaml_quotes nQuotes = SEA5KG_YAML_QUOTES_NONE;
    std::string sError;
    if (!line.sValue.empty() && line.sValue[0] == '"') {
      nQuotes = SEA5KG_YAML_QUOTES_DOUBLE;
      yaml_helpers::decode_double_quoted(line.sValue, sValue, sError);
    } else if (!line.sValue.empty() && line.sValue[0] == '\'') {
      nQuotes = SEA5KG_YAML_QUOTES_SINGLE;
      sValue = yaml_helpers::decode_single_quoted(line.sValue);
    }
    pNode->set_value_with_quotes(sValue, nQuotes); // as it was written in the file
    this->commentFromLine(pNode, line);
  }

  // The name of the key of the line, and the quotes it was written with
  static std::string keyName(const yaml_source_line &line, yaml_quotes &nQuotes) {
    nQuotes = SEA5KG_YAML_QUOTES_NONE;
    std::string sName = line.sKey;
    std::string sError;
    if (!line.sKey.empty() && line.sKey[0] == '"') {
      nQuotes = SEA5KG_YAML_QUOTES_DOUBLE;
      yaml_helpers::decode_double_quoted(line.sKey, sName, sError);
    } else if (!line.sKey.empty() && line.sKey[0] == '\'') {
      nQuotes = SEA5KG_YAML_QUOTES_SINGLE;
      sName = yaml_helpers::decode_single_quoted(line.sKey);
    }
    return sName;
  }

  // -----------------------------------------------------------------
  // the empty lines and the comment lines

  void addEmptyNode(yaml_node *pContainer, const yaml_source_line &line, const std::vector<int> &vIndents) {
    yaml_node *pNode = new yaml_node(pContainer, m_pYaml, this->place(line), SEA5KG_YAML_NODE_EMPTY);
    this->commentFromLine(pNode, line);
    pNode->set_node_indents(vIndents);
    pContainer->append_element(pNode);
  }

  // The lines that waited: they are a part of pContainer (they stood before the line
  // that is a part of it)
  void flushPending(yaml_node *pContainer, const std::vector<int> &vIndents) {
    for (size_t i = 0; i < m_vPending.size(); i++) {
      this->addEmptyNode(pContainer, m_vPending[i], vIndents);
    }
    m_vPending.clear();
  }

  // The empty lines and the comment lines before the next line with content. An empty
  // line is a part of what the next line is a part of: it waits. A comment goes the
  // same way — unless the next line is less indented than it: then the comment closes
  // the block it stands in, and it is a part of pContainer
  void takeEmptyLines(yaml_node *pContainer, const std::vector<int> &vIndents) {
    while (m_nPos < m_vLines.size() && m_vLines[m_nPos].bEmpty) {
      const yaml_source_line &line = m_vLines[m_nPos];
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
  bool addEntry(yaml_node *pMap, const yaml_source_line &line, const std::vector<int> &vIndents) {
    yaml_quotes nNameQuotes;
    std::string sName = this->keyName(line, nNameQuotes);
    if (pMap->has_element(sName)) {
      this->fail(
        line,
        "the key '" + sName + "' is already there, on the line " +
          yaml_helpers::int_to_str(pMap->get_element(sName)->get_line_number() + 1)
      );
      return false;
    }
    yaml_node *pNode = new yaml_node(pMap, m_pYaml, this->place(line), SEA5KG_YAML_NODE_UNDEFINED);
    pNode->set_name(sName, nNameQuotes);
    this->commentFromLine(pNode, line);
    pNode->set_node_indents(vIndents);
    pMap->set_element(sName, pNode);
    if (line.hasValue()) {
      this->applyScalar(pNode, line);
      return true;
    }
    return this->fillFromNextLines(pNode, line.nContentColumn, vIndents, true);
  }

  // The entry written as '? key' on one line and ': value' on the next one (PyYAML
  // writes a key longer than 128 characters this way)
  bool
  addExplicitEntry(yaml_node *pMap, const yaml_source_line &keyLine, int nIndent, const std::vector<int> &vIndents) {
    this->takeEmptyLines(pMap, vIndents);
    if (m_nPos >= m_vLines.size() || !m_vLines[m_nPos].bExplicitValue || m_vLines[m_nPos].nIndent != nIndent) {
      this->fail(keyLine, "expected ': value' on the next line after '? key'");
      return false;
    }
    const yaml_source_line &line = m_vLines[m_nPos];
    this->flushPending(pMap, vIndents);
    m_nPos++;
    yaml_quotes nNameQuotes;
    std::string sName = this->keyName(keyLine, nNameQuotes);
    if (pMap->has_element(sName)) {
      this->fail(
        keyLine,
        "the key '" + sName + "' is already there, on the line " +
          yaml_helpers::int_to_str(pMap->get_element(sName)->get_line_number() + 1)
      );
      return false;
    }
    // the value is a scalar, or a mapping (an array) that begins on the line of the ':'
    yaml_node *pNode = new yaml_node(pMap, m_pYaml, this->place(keyLine), SEA5KG_YAML_NODE_UNDEFINED);
    pNode->set_name(sName, nNameQuotes);
    this->commentFromLine(pNode, line);
    pNode->set_node_indents(vIndents);
    pMap->set_element(sName, pNode);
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
  bool parseMapping(yaml_node *pMap, int nIndent, const std::vector<int> &vIndents) {
    for (;;) {
      this->takeEmptyLines(pMap, vIndents);
      if (m_nPos >= m_vLines.size()) {
        return true;
      }
      const yaml_source_line &line = m_vLines[m_nPos];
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
  bool parseArray(yaml_node *pArray, int nArrayColumn, const std::vector<int> &vIndents, int nIndent) {
    std::vector<int> vItems = this->deeper(vIndents, nIndent - nArrayColumn);
    for (;;) {
      this->takeEmptyLines(pArray, vItems);
      if (m_nPos >= m_vLines.size()) {
        return true;
      }
      const yaml_source_line &line = m_vLines[m_nPos];
      if (line.nIndent != nIndent || line.vDashes.empty() || line.vDashes[0] != nIndent) {
        return true;
      }
      this->flushPending(pArray, vItems);
      m_nPos++;
      yaml_node *pItem = new yaml_node(pArray, m_pYaml, this->place(line), SEA5KG_YAML_NODE_UNDEFINED);
      pItem->set_node_indents(vItems);
      pArray->append_element(pItem);
      // an item takes a block on the following lines only when it is deeper than its '-':
      // an array on that column holds the next items
      if (!this->fillFromLine(pItem, line, nIndent, vItems, 0, false)) {
        return false;
      }
      if (pItem->is_undefined()) {
        // '-' alone (maybe with a comment): the item is an empty value, the way it
        // always was in the library
        pItem->do_value();
        pItem->set_value_with_quotes("", SEA5KG_YAML_QUOTES_NONE);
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
    yaml_node *pNode,
    const yaml_source_line &line,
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
      pNode->do_map();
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
    yaml_node *pNode, const yaml_source_line &line, int nNodeColumn, const std::vector<int> &vIndents, size_t nDash
  ) {
    pNode->do_array();
    int nItemColumn = line.vDashes[nDash];
    std::vector<int> vItems = this->deeper(vIndents, nItemColumn - nNodeColumn);
    yaml_node *pItem = new yaml_node(pNode, m_pYaml, this->place(line), SEA5KG_YAML_NODE_UNDEFINED);
    pItem->set_node_indents(vItems);
    pNode->append_element(pItem);
    if (!this->fillFromLine(pItem, line, nItemColumn, vItems, nDash, false)) {
      return false;
    }
    return this->parseArray(pNode, nNodeColumn, vIndents, nItemColumn);
  }

  // pNode is a node without a value on its line (an undefined node on the column
  // nNodeColumn): its value is what stands on the following lines, deeper — or an array
  // on the same column as the node (bArrayOnColumn: PyYAML writes an array under its key
  // this way); or there is nothing, and the node stays undefined (null)
  bool fillFromNextLines(yaml_node *pNode, int nNodeColumn, const std::vector<int> &vIndents, bool bArrayOnColumn) {
    size_t nNext = m_nPos;
    while (nNext < m_vLines.size() && m_vLines[nNext].bEmpty) {
      nNext++;
    }
    if (nNext >= m_vLines.size()) {
      return true;
    }
    const yaml_source_line &next = m_vLines[nNext];
    if (next.nIndent > nNodeColumn || (bArrayOnColumn && next.nIndent == nNodeColumn && !next.vDashes.empty())) {
      if (!next.vDashes.empty()) {
        pNode->do_array();
        return this->parseArray(pNode, nNodeColumn, vIndents, next.nIndent);
      }
      if (next.bHasKey && !next.bExplicitValue) {
        pNode->do_map();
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

bool yaml::parse(const std::string &sFileName, const std::string &sBuffer, std::string &sError) {
  this->clear();
  sError = "";
  try {
    delete m_pRoot; // the empty mapping clear() made: the document is built from an undefined root
    m_pRoot = new yaml_node(YAML_NULL, this, yaml_place_in_file(), SEA5KG_YAML_NODE_UNDEFINED);
    m_pRoot->set_place_in_file(yaml_place_in_file(sFileName, 0, ""));
    // the byte order mark at the beginning of the file (editors on windows add it) is not
    // a part of the first name
    std::string sText = sBuffer;
    if (sText.length() >= 3 && sText[0] == '\xEF' && sText[1] == '\xBB' && sText[2] == '\xBF') {
      sText = sText.substr(3);
    }
    std::vector<std::string> vFileLines = yaml_helpers::split_to_lines(sText);
    yaml_lines_reader reader(vFileLines);
    m_bStartMarker = false;
    m_bEndMarker = false;
    std::vector<yaml_source_line> vLines;
    for (;;) {
      yaml_source_line line;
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
    yaml_tree_builder builder(this, sFileName, vLines);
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
  return YAML_NULL;
}

const yaml_value *yaml_value::find(const std::string &sKey) const {
  for (size_t i = 0; i < map.size(); i++) {
    if (map[i].first == sKey) {
      return &map[i].second;
    }
  }
  return YAML_NULL;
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
  char *pEnd = YAML_NULL;
  long long nResult = std::strtoll(scalar.c_str(), &pEnd, 10);
  if (errno != 0 || pEnd == YAML_NULL || *pEnd != '\0') {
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
      sRet += "\\x" + yaml_helpers::hex_lower(c, 2);
      i++;
    } else if (c < 0x80) {
      sRet += static_cast<char>(c);
      i++;
    } else {
      // a sequence of utf-8: as it is, except the characters a YAML reader may take for
      // something else (the controls of the second half, the byte order mark, the
      // non-characters): they are written as \uXXXX
      unsigned int nCodePoint = 0;
      size_t nLength = yaml_helpers::utf8_sequence_length(sValue, i, nCodePoint);
      if (nLength == 0) {
        sRet += "\\x" + yaml_helpers::hex_lower(c, 2);
        i++;
      } else if ((nCodePoint >= 0x80 && nCodePoint <= 0x9F) || nCodePoint == 0xFEFF ||
                 (nCodePoint >= 0xFFFE && nCodePoint <= 0xFFFF)) {
        sRet += "\\u" + yaml_helpers::hex_lower(nCodePoint, 4);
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

bool parse(const std::string &sText, yaml_value &root, std::string &sError) {
  yaml yaml;
  if (!yaml.load_from_string("yaml", sText, sError)) {
    return false;
  }
  root = yaml_value();
  yaml_helpers::node_to_value(yaml.get_root(), root);
  return true;
}

std::string to_string(const yaml_value &root) {
  std::string sOut;
  if (root.is_map() && root.map.empty()) {
    return "{}\n";
  }
  if (root.is_sequence() && root.seq.empty()) {
    return "[]\n";
  }
  yaml_helpers::write_node(root, 0, sOut);
  return sOut;
}

// ---------------------------------------------------------------------
// the difference of two documents (issue #21)

namespace {

// The value as one text: two values with the same text are the same value. A scalar is its
// text with a mark of its quotes (unless they are ignored), a mapping is its pairs by key —
// sorted, the order of the keys is not a change —, an array is its items in their order
std::string diff_value_text(const yaml_value &v, bool bIgnoreQuotes) {
  std::string sRet;
  if (v.is_map()) {
    std::vector<std::string> vPairs;
    for (size_t i = 0; i < v.map.size(); i++) {
      vPairs.push_back(
        "k" + yaml_helpers::int_to_str(static_cast<int>(v.map[i].first.length())) + ":" + v.map[i].first +
        diff_value_text(v.map[i].second, bIgnoreQuotes)
      );
    }
    std::sort(vPairs.begin(), vPairs.end());
    sRet = "{";
    for (size_t i = 0; i < vPairs.size(); i++) {
      sRet += vPairs[i];
    }
    return sRet + "}";
  }
  if (v.is_sequence()) {
    sRet = "[";
    for (size_t i = 0; i < v.seq.size(); i++) {
      sRet += diff_value_text(v.seq[i], bIgnoreQuotes);
    }
    return sRet + "]";
  }
  sRet = (v.quoted && !bIgnoreQuotes) ? "s1:" : "s0:";
  sRet += yaml_helpers::int_to_str(static_cast<int>(v.scalar.length())) + ":" + v.scalar;
  return sRet;
}

bool diff_same_scalar(const yaml_value &a, const yaml_value &b, const yaml_diff_options &options) {
  return a.scalar == b.scalar && (options.ignore_quotes || a.quoted == b.quoted);
}

struct DiffContext {
  const yaml_diff_options *pOptions;
  std::vector<yaml_change> *pChanges;
  yaml_node *pOldRoot;
  yaml_node *pNewRoot;
};

// The node the way leads to in the document (NULL when there is no such element)
yaml_node *diff_node_at(yaml_node *pRoot, const std::vector<yaml_path_step> &vSteps) {
  yaml_node *pNode = pRoot;
  for (size_t i = 0; i < vSteps.size() && pNode != YAML_NULL; i++) {
    const yaml_path_step &step = vSteps[i];
    if (step.b_index) {
      if (!pNode->is_array() || step.n_index < 0 || step.n_index >= pNode->get_length()) {
        return YAML_NULL;
      }
      pNode = pNode->get_element(step.n_index);
    } else {
      if (!pNode->is_map() || !pNode->has_element(step.s_key)) {
        return YAML_NULL;
      }
      pNode = pNode->get_element(step.s_key);
    }
  }
  return pNode;
}

yaml_path_step diff_key_step(const std::string &sKey) {
  yaml_path_step step;
  step.b_index = false;
  step.s_key = sKey;
  return step;
}

yaml_path_step diff_index_step(int nIndex) {
  yaml_path_step step;
  step.b_index = true;
  step.n_index = nIndex;
  return step;
}

void diff_emit(
  yaml_change_kind nKind,
  const std::vector<yaml_path_step> &vOld,
  const std::vector<yaml_path_step> &vNew,
  const DiffContext &ctx
) {
  yaml_change change;
  change.kind = nKind;
  change.steps_old = vOld;
  change.steps_new = vNew;
  change.path = yaml_path_to_string(vNew);
  if (nKind != yaml_change_kind::added) {
    change.before = yaml_cursor(diff_node_at(ctx.pOldRoot, vOld));
  }
  if (nKind != yaml_change_kind::removed) {
    change.after = yaml_cursor(diff_node_at(ctx.pNewRoot, vNew));
  }
  std::vector<yaml_path_step> vParent = vNew;
  if (!vParent.empty()) {
    vParent.pop_back();
    change.parent_in_new = yaml_cursor(diff_node_at(ctx.pNewRoot, vParent)); // the whole document has no parent
  }
  ctx.pChanges->push_back(change);
}

void diff_values(
  const yaml_value &a,
  const yaml_value &b,
  std::vector<yaml_path_step> &vOld,
  std::vector<yaml_path_step> &vNew,
  const DiffContext &ctx
);

// The changes of an array go from its end to its beginning: so they can be applied one by one
// and the places stay right (what is applied does not move what is still to be applied)
void diff_sequences(
  const yaml_value &a,
  const yaml_value &b,
  std::vector<yaml_path_step> &vOld,
  std::vector<yaml_path_step> &vNew,
  const DiffContext &ctx
) {
  int n = static_cast<int>(a.seq.size());
  int m = static_cast<int>(b.seq.size());
  const yaml_diff_options &options = *ctx.pOptions;
  if (options.sequences_as_sets) {
    // an item that is in both is not a change; what is added goes to the end of the old array
    std::map<std::string, int> mOldCounts;
    std::map<std::string, int> mNewCounts;
    for (int i = 0; i < n; i++) {
      mOldCounts[diff_value_text(a.seq[i], options.ignore_quotes)]++;
    }
    for (int j = 0; j < m; j++) {
      mNewCounts[diff_value_text(b.seq[j], options.ignore_quotes)]++;
    }
    for (int j = m - 1; j >= 0; j--) {
      std::string sText = diff_value_text(b.seq[j], options.ignore_quotes);
      if (mOldCounts[sText] > 0) {
        mOldCounts[sText]--;
        continue;
      }
      vOld.push_back(diff_index_step(-1));
      vNew.push_back(diff_index_step(j));
      diff_emit(yaml_change_kind::added, vOld, vNew, ctx);
      vOld.pop_back();
      vNew.pop_back();
    }
    for (int i = n - 1; i >= 0; i--) {
      std::string sText = diff_value_text(a.seq[i], options.ignore_quotes);
      if (mNewCounts[sText] > 0) {
        mNewCounts[sText]--;
        continue;
      }
      vOld.push_back(diff_index_step(i));
      vNew.push_back(diff_index_step(i));
      diff_emit(yaml_change_kind::removed, vOld, vNew, ctx);
      vOld.pop_back();
      vNew.pop_back();
    }
    return;
  }
  // the items are known by a key (an id, a name): compared by it, not by their place
  if (!options.sequence_key.empty()) {
    bool bKeyed = true;
    std::map<std::string, int> mOld;
    std::map<std::string, int> mNew;
    for (int i = 0; i < n && bKeyed; i++) {
      const yaml_value *pKey = a.seq[i].is_map() ? a.seq[i].find(options.sequence_key) : YAML_NULL;
      bKeyed = pKey != YAML_NULL && pKey->is_scalar() && mOld.count(diff_value_text(*pKey, options.ignore_quotes)) == 0;
      if (bKeyed) {
        mOld[diff_value_text(*pKey, options.ignore_quotes)] = i;
      }
    }
    for (int j = 0; j < m && bKeyed; j++) {
      const yaml_value *pKey = b.seq[j].is_map() ? b.seq[j].find(options.sequence_key) : YAML_NULL;
      bKeyed = pKey != YAML_NULL && pKey->is_scalar() && mNew.count(diff_value_text(*pKey, options.ignore_quotes)) == 0;
      if (bKeyed) {
        mNew[diff_value_text(*pKey, options.ignore_quotes)] = j;
      }
    }
    if (bKeyed) {
      for (int i = n - 1; i >= 0; i--) {
        const yaml_value &pKey = *a.seq[i].find(options.sequence_key);
        std::map<std::string, int>::iterator it = mNew.find(diff_value_text(pKey, options.ignore_quotes));
        vOld.push_back(diff_index_step(i));
        vNew.push_back(diff_index_step(it != mNew.end() ? it->second : i));
        if (it != mNew.end()) {
          diff_values(a.seq[i], b.seq[it->second], vOld, vNew, ctx);
        } else {
          diff_emit(yaml_change_kind::removed, vOld, vNew, ctx);
        }
        vOld.pop_back();
        vNew.pop_back();
      }
      for (int j = m - 1; j >= 0; j--) {
        const yaml_value &pKey = *b.seq[j].find(options.sequence_key);
        if (mOld.count(diff_value_text(pKey, options.ignore_quotes)) > 0) {
          continue;
        }
        vOld.push_back(diff_index_step(j));
        vNew.push_back(diff_index_step(j));
        diff_emit(yaml_change_kind::added, vOld, vNew, ctx);
        vOld.pop_back();
        vNew.pop_back();
      }
      return;
    }
  }
  // by their place: the longest common subsequence of the items; between two items that are
  // in both arrays the removed and the added items are paired as changed, when they are as many
  if (static_cast<long>(n) * static_cast<long>(m) > 4000000) {
    // too many items for the table: the items are compared place by place
    for (int i = (n > m ? n : m) - 1; i >= 0; i--) {
      vOld.push_back(diff_index_step(i));
      vNew.push_back(diff_index_step(i));
      if (i < n && i < m) {
        diff_values(a.seq[i], b.seq[i], vOld, vNew, ctx);
      } else if (i < n) {
        diff_emit(yaml_change_kind::removed, vOld, vNew, ctx);
      } else {
        diff_emit(yaml_change_kind::added, vOld, vNew, ctx);
      }
      vOld.pop_back();
      vNew.pop_back();
    }
    return;
  }
  std::vector<std::vector<int>> vTable(n + 1, std::vector<int>(m + 1, 0));
  for (int i = 1; i <= n; i++) {
    for (int j = 1; j <= m; j++) {
      vTable[i][j] =
        diff_value_text(a.seq[i - 1], options.ignore_quotes) == diff_value_text(b.seq[j - 1], options.ignore_quotes)
          ? vTable[i - 1][j - 1] + 1
          : (vTable[i - 1][j] >= vTable[i][j - 1] ? vTable[i - 1][j] : vTable[i][j - 1]);
    }
  }
  std::vector<int> vGapOld; // the items of the old array between two common ones (from the end)
  std::vector<int> vGapNew;
  // The items of the gap are written out — paired as changed when they are as many. The
  // changes go from the end of the array to its beginning, so they can be applied one by one
  // and the places stay right: what is applied does not move what is still to be applied.
  // A removed item is named by its place in the old array (the part of the old array before
  // the gap is still untouched when it is applied); an added one is put right after that
  // part — iCurrent is how long the part is when the gap is reached, without the removed items
  auto flushGap = [&](int iCurrent) {
    if (vGapOld.size() == vGapNew.size()) {
      for (size_t t = 0; t < vGapOld.size(); t++) {
        vOld.push_back(diff_index_step(vGapOld[t]));
        vNew.push_back(diff_index_step(vGapNew[t]));
        diff_values(a.seq[vGapOld[t]], b.seq[vGapNew[t]], vOld, vNew, ctx);
        vOld.pop_back();
        vNew.pop_back();
      }
    } else {
      for (size_t t = 0; t < vGapOld.size(); t++) {
        vOld.push_back(diff_index_step(vGapOld[t]));
        vNew.push_back(diff_index_step(vGapOld[t]));
        diff_emit(yaml_change_kind::removed, vOld, vNew, ctx);
        vOld.pop_back();
        vNew.pop_back();
      }
      int iGap = vGapOld.empty() ? iCurrent : vGapOld.back();
      for (size_t t = 0; t < vGapNew.size(); t++) {
        vOld.push_back(diff_index_step(iGap));
        vNew.push_back(diff_index_step(vGapNew[t]));
        diff_emit(yaml_change_kind::added, vOld, vNew, ctx);
        vOld.pop_back();
        vNew.pop_back();
      }
    }
    vGapOld.clear();
    vGapNew.clear();
  };
  int i = n;
  int j = m;
  while (i > 0 || j > 0) {
    if (i > 0 && j > 0 &&
        diff_value_text(a.seq[i - 1], options.ignore_quotes) == diff_value_text(b.seq[j - 1], options.ignore_quotes)) {
      flushGap(i);
      i--;
      j--;
    } else if (j > 0 && (i == 0 || vTable[i][j - 1] >= vTable[i - 1][j])) {
      vGapNew.push_back(j - 1);
      j--;
    } else {
      vGapOld.push_back(i - 1);
      i--;
    }
  }
  flushGap(i);
}

void diff_values(
  const yaml_value &a,
  const yaml_value &b,
  std::vector<yaml_path_step> &vOld,
  std::vector<yaml_path_step> &vNew,
  const DiffContext &ctx
) {
  if (a.is_map() && b.is_map()) {
    for (size_t i = 0; i < a.map.size(); i++) {
      const yaml_value *pb = b.find(a.map[i].first);
      vOld.push_back(diff_key_step(a.map[i].first));
      vNew.push_back(diff_key_step(a.map[i].first));
      if (pb != YAML_NULL) {
        diff_values(a.map[i].second, *pb, vOld, vNew, ctx);
      } else {
        diff_emit(yaml_change_kind::removed, vOld, vNew, ctx);
      }
      vOld.pop_back();
      vNew.pop_back();
    }
    for (size_t i = 0; i < b.map.size(); i++) {
      if (a.find(b.map[i].first) == YAML_NULL) {
        vOld.push_back(diff_key_step(b.map[i].first));
        vNew.push_back(diff_key_step(b.map[i].first));
        diff_emit(yaml_change_kind::added, vOld, vNew, ctx);
        vOld.pop_back();
        vNew.pop_back();
      }
    }
    return;
  }
  if (a.is_sequence() && b.is_sequence()) {
    diff_sequences(a, b, vOld, vNew, ctx);
    return;
  }
  if (a.is_scalar() && b.is_scalar()) {
    if (!diff_same_scalar(a, b, *ctx.pOptions)) {
      diff_emit(yaml_change_kind::changed, vOld, vNew, ctx);
    }
    return;
  }
  // a value of another kind: a scalar where a collection was, a mapping where an array was
  diff_emit(yaml_change_kind::changed, vOld, vNew, ctx);
}

// The element of a cursor as text for a message: a scalar with the marks of its quotes (a
// line break in it is escaped), a collection by its content — the first elements only
std::string diff_describe(const yaml_cursor &cursor, int nDepth) {
  yaml_node *pNode = cursor.node();
  if (pNode == YAML_NULL) {
    return "<none>";
  }
  if (pNode->is_undefined()) {
    return "<nothing>";
  }
  if (pNode->is_value()) {
    const std::string &sValue = pNode->get_value();
    bool bControl = false;
    for (size_t i = 0; i < sValue.length(); i++) {
      bControl = bControl || static_cast<unsigned char>(sValue[i]) < 0x20;
    }
    if (pNode->get_value_quotes() == SEA5KG_YAML_QUOTES_DOUBLE || bControl) {
      return quote(sValue);
    }
    if (pNode->get_value_quotes() == SEA5KG_YAML_QUOTES_SINGLE) {
      return "'" + sValue + "'";
    }
    return sValue.empty() ? "<empty>" : sValue;
  }
  if (nDepth >= 2) {
    return pNode->is_map() ? "{…}" : "[…]";
  }
  std::string sRet = pNode->is_map() ? "{" : "[";
  if (pNode->is_map()) {
    std::vector<std::string> vKeys = pNode->get_keys();
    for (size_t i = 0; i < vKeys.size() && i < 5; i++) {
      sRet +=
        (i > 0 ? ", " : "") + vKeys[i] + ": " + diff_describe(yaml_cursor(pNode->get_element(vKeys[i])), nDepth + 1);
    }
    if (vKeys.size() > 5) {
      sRet += ", …";
    }
  } else {
    for (int i = 0; i < pNode->get_length() && i < 5; i++) {
      sRet += (i > 0 ? ", " : "") + diff_describe(yaml_cursor(pNode->get_element(i)), nDepth + 1);
    }
    if (pNode->get_length() > 5) {
      sRet += ", …";
    }
  }
  return sRet + (pNode->is_map() ? "}" : "]");
}

} // namespace

std::string yaml_path_to_string(const std::vector<yaml_path_step> &vSteps) {
  std::string sRet;
  for (size_t i = 0; i < vSteps.size(); i++) {
    const yaml_path_step &step = vSteps[i];
    if (step.b_index) {
      sRet += step.n_index < 0 ? "[end]" : "[" + yaml_helpers::int_to_str(step.n_index) + "]";
    } else {
      const std::string &sKey = step.s_key;
      bool bQuote = sKey.empty() || sKey[0] == ' ' || sKey[sKey.length() - 1] == ' ' ||
                    sKey.find_first_of("/[]{}:,") != std::string::npos || sKey.find(": ") != std::string::npos ||
                    sKey.find(" #") != std::string::npos;
      if (!sRet.empty()) {
        sRet += "/";
      }
      sRet += bQuote ? quote(sKey) : sKey;
    }
  }
  return sRet;
}

std::string yaml_change::to_string() const {
  std::string sWhat = path.empty() ? "(the document)" : path;
  switch (kind) {
  case yaml_change_kind::added:
    return "+ " + sWhat + ": " + diff_describe(after, 0);
  case yaml_change_kind::removed:
    return "- " + sWhat + ": " + diff_describe(before, 0);
  case yaml_change_kind::changed:
    return "~ " + sWhat + ": " + diff_describe(before, 0) + " -> " + diff_describe(after, 0);
  }
  return sWhat;
}

std::vector<yaml_change> yaml::diff(const yaml &old, const yaml_diff_options &options) const {
  std::vector<yaml_change> vChanges;
  yaml_value a;
  yaml_value b;
  yaml_helpers::node_to_value(old.get_root(), a);
  yaml_helpers::node_to_value(this->get_root(), b);
  DiffContext ctx;
  ctx.pOptions = &options;
  ctx.pChanges = &vChanges;
  ctx.pOldRoot = old.get_root();
  ctx.pNewRoot = this->get_root();
  std::vector<yaml_path_step> vOld;
  std::vector<yaml_path_step> vNew;
  bool bOldEmpty = (a.is_map() && a.map.empty()) || (a.is_sequence() && a.seq.empty());
  bool bNewEmpty = (b.is_map() && b.map.empty()) || (b.is_sequence() && b.seq.empty());
  if (bOldEmpty && !bNewEmpty) {
    // the old document is empty: the whole of the new one is added (a first reading is a diff
    // with nothing)
    diff_emit(yaml_change_kind::added, vOld, vNew, ctx);
    return vChanges;
  }
  diff_values(a, b, vOld, vNew, ctx);
  return vChanges;
}

bool yaml::apply(const std::vector<yaml_change> &changes) {
  bool bOk = true;
  for (size_t i = 0; i < changes.size(); i++) {
    if (!this->apply(changes[i])) {
      bOk = false;
    }
  }
  return bOk;
}

bool yaml::apply(const yaml_change &change) {
  // the mapping (the array) the element is in, by its way in this document: the mappings (the
  // arrays) on the way that are not there yet are made
  yaml_node *pParent = m_pRoot;
  for (size_t i = 0; i + 1 < change.steps_old.size(); i++) {
    const yaml_path_step &step = change.steps_old[i];
    const yaml_path_step &next = change.steps_old[i + 1];
    if (pParent->is_undefined()) {
      if (next.b_index) {
        pParent->do_array();
      } else {
        pParent->do_map();
      }
    }
    if (step.b_index) {
      if (!pParent->is_array()) {
        return false;
      }
      if (step.n_index < pParent->get_length()) {
        pParent = pParent->get_element(step.n_index);
      } else if (step.n_index == pParent->get_length()) {
        yaml_node *pItem = new yaml_node(
          pParent, this, yaml_place_in_file(), next.b_index ? SEA5KG_YAML_NODE_ARRAY : SEA5KG_YAML_NODE_MAP
        );
        pParent->append_element(pItem);
        pParent = pItem;
      } else {
        return false;
      }
    } else {
      if (!pParent->is_map()) {
        return false;
      }
      if (pParent->has_element(step.s_key)) {
        pParent = pParent->get_element(step.s_key);
      } else {
        yaml_node *pItem = new yaml_node(
          pParent, this, yaml_place_in_file(), next.b_index ? SEA5KG_YAML_NODE_ARRAY : SEA5KG_YAML_NODE_MAP
        );
        pParent->set_element(step.s_key, pItem);
        pParent = pItem;
      }
    }
  }
  if (change.steps_old.empty()) {
    // the whole document: the root becomes the root of the new document
    yaml_node *pNewRoot = change.after.node();
    if (pNewRoot == YAML_NULL || change.kind != yaml_change_kind::added) {
      return false;
    }
    delete m_pRoot;
    m_pRoot = pNewRoot->clone(YAML_NULL);
    m_bStartMarker = false;
    m_bEndMarker = false;
    return true;
  }
  const yaml_path_step &last = change.steps_old.back();
  yaml_node *pAfter = change.after.node();
  if (change.kind == yaml_change_kind::removed) {
    if (last.b_index) {
      return pParent->is_array() && last.n_index >= 0 && last.n_index < pParent->get_length() &&
             pParent->remove_element(last.n_index);
    }
    return pParent->is_map() && pParent->has_element(last.s_key) && pParent->remove_element(last.s_key);
  }
  if (pAfter == YAML_NULL) {
    return false;
  }
  if (change.kind == yaml_change_kind::added) {
    yaml_node *pCopy = pAfter->clone(pParent);
    if (last.b_index) {
      if (!pParent->is_array()) {
        delete pCopy;
        return false;
      }
      if (last.n_index < 0) {
        return pParent->append_element(pCopy);
      }
      if (!pParent->insert_element(last.n_index, pCopy)) {
        delete pCopy;
        return false;
      }
      return true;
    }
    if (!pParent->is_map()) {
      delete pCopy;
      return false;
    }
    return pParent->set_element(last.s_key, pCopy);
  }
  // changed: the value is set on the element itself when both are values (the element keeps
  // its place in the file, its comment); else the element is replaced by a copy of the new one
  yaml_node *pBefore = YAML_NULL;
  if (last.b_index) {
    if (pParent->is_array() && last.n_index >= 0 && last.n_index < pParent->get_length()) {
      pBefore = pParent->get_element(last.n_index);
    }
  } else if (pParent->is_map() && pParent->has_element(last.s_key)) {
    pBefore = pParent->get_element(last.s_key);
  }
  if (pBefore == YAML_NULL) {
    return false;
  }
  if (pBefore->is_value() && pAfter->is_value()) {
    pBefore->set_value_with_quotes(pAfter->get_value(), pAfter->get_value_quotes());
    return true;
  }
  yaml_node *pCopy = pAfter->clone(pParent);
  if (last.b_index) {
    pParent->remove_element(last.n_index);
    return pParent->insert_element(last.n_index, pCopy);
  }
  return pParent->set_element(last.s_key, pCopy);
}

} // namespace sea5kg
