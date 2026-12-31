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

#ifndef WSJCPP_YAML_H
#define WSJCPP_YAML_H

#include <cstddef>
#include <iostream>
#include <map>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unordered_map>
#include <utility>
#include <vector>

namespace sea5kg {

enum yaml_node_type {
  WSJCPP_YAML_NODE_UNDEFINED = 0,
  WSJCPP_YAML_NODE_EMPTY = 1,
  WSJCPP_YAML_NODE_ARRAY = 2,
  WSJCPP_YAML_NODE_MAP = 3,
  WSJCPP_YAML_NODE_VALUE = 4
};

enum yaml_quotes { WSJCPP_YAML_QUOTES_NONE, WSJCPP_YAML_QUOTES_DOUBLE, WSJCPP_YAML_QUOTES_SINGLE };

class yaml_place_in_file {
public:
  yaml_place_in_file();
  yaml_place_in_file(const std::string &sFilename, int nNumberOfLine, const std::string &sLine);

  std::string getFilename() const;
  void setFilename(const std::string &sFilename);

  int getNumberOfLine() const;
  void setNumberOfLine(int nNumberOfLine);

  std::string getLine() const;
  void setLine(const std::string &sLine);
  std::string getForLogFormat();

private:
  std::string m_sFilename;
  int m_nNumberOfLine;
  std::string m_sLine;
};

class yaml_logger {
public:
  virtual void err(const std::string &TAG, const std::string &sMessage) = 0;
  virtual void throw_err(const std::string &TAG, const std::string &sMessage) = 0;
  virtual void warn(const std::string &TAG, const std::string &sMessage) = 0;
  virtual void info(const std::string &TAG, const std::string &sMessage) = 0;
};

class yaml_node {
public:
  yaml_node(
    yaml_node *pParent, yaml_logger *pLog, const yaml_place_in_file &placeInFile, yaml_node_type nItemType
  );
  ~yaml_node();
  // the node owns its children: a copy would delete them twice — there is clone()
  yaml_node(const yaml_node &) = delete;
  yaml_node &operator=(const yaml_node &) = delete;
  yaml_node *getParent();

  yaml_place_in_file get_place_in_file();
  void set_place_in_file(const yaml_place_in_file &placeInFile);

  void set_comment(const std::string &sComment);
  // The spaces between the text of a line and the '#' of its comment, as they were in the file
  // (one space for a comment made by code): a line with a comment is written back the way it
  // was written
  void set_comment_spacing(const std::string &sSpaces);
  const std::string &comment_spacing() const {
    return m_sSpacesBeforeComment;
  }
  std::string get_comment();

  // The name of the node. A name made by code (the node was not read from a file) that can not
  // stand in a YAML file as it is - it looks like a number or like null or a boolean, it starts
  // with a sign of YAML, it holds ': ' or ' #' - is written in double quotes: the quotes are
  // chosen here. A name read from a file keeps the way it was written
  void set_name(const std::string &sName, yaml_quotes nNameQuotes = WSJCPP_YAML_QUOTES_NONE);
  std::string get_name();
  yaml_quotes get_name_quotes();

  bool isEmpty();
  void doEmpty();

  bool is_undefined();

  // a value that is not there: an undefined node (nothing after the colon), or a value that
  // is empty, 'null' or '~' written without quotes
  bool is_null();

  // the value is an integer written without quotes — and the integer itself (val_int64 gives
  // false when it is not; the value must fit in a long long)
  bool is_int64();
  bool val_int64(long long &nValue);

  void do_array();
  void do_map();
  void do_value();

  bool is_map();
  bool has_element(const std::string &sName);
  yaml_node *get_element(const std::string &sName);
  // The element with the name, or NULL when the map has no such element — and when the node
  // is not a map (get_element throws in both cases)
  yaml_node *find_element(const std::string &sName);
  // the children in the order of the document, without the lines that hold nothing (the empty
  // lines and the comment lines of the file)
  std::vector<yaml_node *> get_elements();
  // a deep copy of the node with its children, as a child of pParent (NULL for a root)
  yaml_node *clone(yaml_node *pParent);
  // Adds the element to the map, or replaces the element the map has under this name (it is
  // deleted); the element gets the name when it has none. The map owns the element from now on
  bool setElement(const std::string &sName, yaml_node *pItem);
  bool remove_element(const std::string &sName);
  std::vector<std::string> getKeys();

  bool setElementValue(
    const std::string &sName,
    const std::string &sValue,
    yaml_quotes nNameQuotes = WSJCPP_YAML_QUOTES_NONE,
    yaml_quotes nValueQuotes = WSJCPP_YAML_QUOTES_NONE
  );

  bool createElementMap(const std::string &sName, yaml_quotes nNameQuotes = WSJCPP_YAML_QUOTES_NONE);
  yaml_node *createElementMap();
  bool createElementArray(const std::string &sName, yaml_quotes nNameQuotes = WSJCPP_YAML_QUOTES_NONE);

  bool is_array();
  int getLength();
  yaml_node *get_element(int i);
  bool appendElement(yaml_node *pItem);
  bool appendElementValue(const std::string &sValue, yaml_quotes nValueQuotes = WSJCPP_YAML_QUOTES_NONE);
  // a new mapping (a new array) as the last item of the array
  yaml_node *append_element_map();
  yaml_node *append_element_array();
  bool remove_element(int i);

  bool is_value();

  std::string get_value(); // contains only strings

  // The value of the node, made by code. It is written so that it is read back as this text:
  // a value that would be read as something else - a number, null, a boolean (yes, no, on, off
  // and y, n count as booleans in YAML 1.1) - or that can not be written as it is (a line
  // break in it, a sign of YAML in front, ': ' or ' #' in it) is written in double quotes,
  // when no quotes were asked for
  void setValue(const std::string &sValue, yaml_quotes nQuotes = WSJCPP_YAML_QUOTES_NONE);
  // The value is written exactly with these quotes, none chosen for it: for the parser of the
  // library (a value as it was written in the file, even when it looks like a number), and for
  // a number or a boolean set by code as what it is (yaml_cursor::val(int) and the like)
  void set_value_with_quotes(const std::string &sValue, yaml_quotes nQuotes);
  yaml_quotes get_value_quotes();

  std::string getSerializedName();
  std::string toString(std::string sIndent = "");
  std::string getNodeTypeAsString();

  std::string getForLogFormat();
  int getNodeLastIndent();
  std::string getStringNodeLastIndent();
  void setNodeIndents(const std::vector<int> &vNodeIndents);
  int getNodeIndent();

  int getNumberOfLine() const;
  void setNumberOfLine(int nNumberOfLine);

private:
  void throw_error(const std::string &sError);
  void removeLastCharNewLine(std::string &sLine);
  std::string escapingString(const std::string &sVal);
  std::string singleQuotedString(const std::string &sVal);
  bool hasContent(const std::string &sVal);
  bool hasObjects();
  // the index of a map: the name of an element -> its place in m_vObjects (the lines that hold
  // nothing are not in it), kept by setElement, remove_element and set_name; rebuildIndex makes
  // it anew
  void rebuildIndex();
  // The node was not read from a file: it has no line of a file (a clone keeps the line of the
  // node it was made from)
  bool made_by_code() const {
    return m_placeInFile.getLine().empty();
  }
  // The indent of a node made by code: two spaces deeper than the node it was attached to
  // (setElement, appendElement). The indents of a node read from a file were set by the parser
  // (m_b_indent_set), they are kept
  void default_indent();
  bool m_b_indent_set;
  std::string TAG;
  yaml_logger *m_pLog;
  yaml_node *m_pParent;
  yaml_place_in_file m_placeInFile;
  yaml_node_type m_nItemType;
  std::vector<yaml_node *> m_vObjects;
  std::unordered_map<std::string, size_t> m_mapIndex;
  std::string m_sValue; // if it is not array or map
  yaml_quotes m_nValueQuotes;
  std::string m_sName;
  yaml_quotes m_nNameQuotes;
  std::string m_sComment;
  std::string m_sSpacesBeforeComment;
  int m_nNodeDiffIndent;
  std::string m_sNodeDiffIndent;
  int m_nNodeIndent;
};

// ---------------------------------------------------------------------

class wsjcpp_yaml_parseble_line {
public:
  wsjcpp_yaml_parseble_line(int nLine);
  wsjcpp_yaml_parseble_line();
  int get_line_number();

  std::string get_prefix();
  int get_indent(); // prefix length
  bool is_array_item();
  std::string get_comment();
  bool has_comment();
  std::string get_name();
  yaml_quotes get_name_quotes();
  bool is_empty_name();
  std::string get_value();
  yaml_quotes get_value_quotes();
  bool is_empty_value();
  bool is_empty_line();

  bool parse_line(const std::string &sLine, std::string &sError);

private:
  void initInstance(int nLine);

  std::string TAG;
  int m_nLineNumber;

  std::string m_sPrefix;
  bool m_bArrayItem;
  std::string m_sComment;
  std::string m_sTagName;
  std::string m_sValue;
  yaml_quotes m_nNameQuotes;
  yaml_quotes m_nValueQuotes;
  bool m_bHasComment;
  bool m_bEmptyLine;

  bool canTagName(const std::string &sVal);
  bool removeStringDoubleQuotes(const std::string &sValue, std::string &sRet, std::string &sError);
  std::string removeStringSingleQuotes(const std::string &sValue);
};

// ---------------------------------------------------------------------

class yaml_cursor {
public:
  yaml_cursor(yaml_node *pCurrentNode);
  yaml_cursor();
  ~yaml_cursor();
  bool is_null() const; // null or undefined
  bool is_undefined() const;

  // value
  bool is_value() const;
  // what the text of the value is (a quoted text is a string, whatever it looks like):
  // an integer written without quotes, a number with a point or an exponent, yes / no / on /
  // off / true / false, or a string — a value that is none of the others (and not null)
  bool is_int() const;
  bool is_float() const;
  bool is_bool() const;
  bool is_string() const;

  // array
  bool is_array() const;
  size_t size() const;
  // yaml_cursor &push(const std::string &sVal);
  // yaml_cursor &push(int nVal);
  // yaml_cursor &push(bool bVal);
  // yaml_cursor &remove(int nIdx);

  // map
  bool is_map() const;
  std::vector<std::string> keys() const;
  bool has_key(const std::string &sKey) const;
  // yaml_cursor &set(const std::string &sName, const std::string &sValue);
  // yaml_cursor &set(const std::string &sName, int nValue);
  // yaml_cursor &set(const std::string &sName, bool bValue);
  // yaml_cursor &remove(const std::string &sKey);

  // comment
  std::string comment();
  yaml_cursor &comment(const std::string &sComment);

  // val
  std::string val_str() const;
  yaml_cursor &val(const std::string &sValue);
  yaml_cursor &val(const char *sValue);
  // the getters take what is_int, is_float, is_bool say and throw on a value of another
  // kind (a quoted text is a string; a whole number is an int, not a float)
  int val_int() const;
  yaml_cursor &val(int nValue);
  float val_float() const;
  yaml_cursor &val(float nValue);
  double val_double() const;
  yaml_cursor &val(double nValue);
  bool val_bool() const;
  yaml_cursor &val(bool bValue);

  // node
  yaml_node *node();

  std::string getCurrentNodePath();

  operator int() const {
    return int(val_int());
  };
  // explicit operator bool() const { return val_bool(); }
  operator std::string() const {
    return val_str();
  };

  // The element of a mapping (the item of an array). An element that is not there yet gives a
  // cursor that names it: a value set through it makes the element (yaml["n1"].val("n0")),
  // and a cursor that goes deeper through it makes a mapping (an array) of it
  // (yaml["m"]["n1"].val("n0"), yaml["arr"][0].val("n0"))
  yaml_cursor operator[](int idx) const;
  yaml_cursor operator[](const std::string &sName) const;
  yaml_cursor operator[](const char *sName) const;

  yaml_cursor &operator=(const char *sVal);
  yaml_cursor &operator=(const std::string &sVal);
  yaml_cursor &operator=(const int &nVal);
  yaml_cursor &operator=(const bool &bVal);

private:
  void initInstance(yaml_node *pCurrentNode);
  // a cursor for the element sName of the mapping pParent (the item idx of the array pParent)
  // that is not there yet
  yaml_cursor pendingElement(yaml_node *pParent, const std::string &sName) const;
  yaml_cursor pendingItem(yaml_node *pParent, int idx) const;
  // The element that was not there yet is made in its parent: a mapping (bAsArray: an array),
  // or a value (nodeForValue); it becomes the current node. The current node, when nothing
  // was pending
  yaml_node *makePending(bool bAsArray);
  yaml_node *nodeForValue();

  std::string TAG;
  yaml_node *m_pCurrentNode;
  bool m_bPending;
  yaml_node *m_pParentForNew;
  std::string m_sNameForNew;
  int m_nIndexForNew;
};

class yaml : public yaml_logger {
public:
  yaml();
  ~yaml();
  // the document owns its tree: a copy would delete it twice
  yaml(const yaml &) = delete;
  yaml &operator=(const yaml &) = delete;
  // makes the document empty again: an empty mapping (the root is not NULL after it)
  void clear();
  void set_logger(yaml_logger *pLog);
  bool loadFromFile(const std::string &sFileName, std::string &sError);
  bool saveToFile(const std::string &sFileName, std::string &sError);
  bool loadFromString(const std::string &sBufferName, const std::string &sBuffer, std::string &sError);
  bool saveToString(std::string &sBuffer, std::string &sError);
  yaml_node *getRoot();

  yaml_cursor getCursor() const;
  yaml_cursor operator[](int idx) const;
  yaml_cursor operator[](const std::string &sName) const;

  // copy functions from WsjcppCore
  static bool readTextFile(const std::string &sFilename, std::string &sOutputContent, std::string &sError);
  static bool writeFile(const std::string &sFilename, const std::string &sContent);
  static std::string &ltrim(std::string &str, const std::string &chars = "\t\n\v\f\r ");
  static std::string &rtrim(std::string &str, const std::string &chars = "\t\n\v\f\r ");
  static std::string &trim(std::string &str, const std::string &chars = "\t\n\v\f\r ");
  static std::string toLower(const std::string &str);

// yaml_logger
#if defined(__CODEGEARC__) && !defined(_WIN64)
  virtual void err(const std::string &TAG, const std::string &sMessage);
  virtual void throw_err(const std::string &TAG, const std::string &sMessage);
  virtual void warn(const std::string &TAG, const std::string &sMessage);
  virtual void info(const std::string &TAG, const std::string &sMessage);
#else
  virtual void err(const std::string &TAG, const std::string &sMessage) override;
  virtual void throw_err(const std::string &TAG, const std::string &sMessage) override;
  virtual void warn(const std::string &TAG, const std::string &sMessage) override;
  virtual void info(const std::string &TAG, const std::string &sMessage) override;
#endif

private:
  std::string TAG;
  yaml_logger *m_pLog;

  // the document as it is written: a document that is an empty array is '[]', one written
  // as '{}' in the file is '{}' again (an empty document is nothing)
  std::string documentText();

  // TODO replace to WsjcppCore::split()
  std::vector<std::string> splitToLines(const std::string &sBuffer);
  bool parse(const std::string &sFileName, const std::string &sBuffer, std::string &sError);

  yaml_node *m_pRoot;
  std::vector<std::string> m_sLines;
  // the document in the file began with '---' and ended with '...': it is written back with them
  bool m_bStartMarker;
  bool m_bEndMarker;
};

// ---------------------------------------------------------------------
// the layer of values

/*! \brief A document of YAML as plain values: what a program works with
 *
 *  Without the nodes, the comments and the way the file was written. A scalar keeps its text
 *  without the quotes; 'quoted' says that it was quoted in the file, so it is a string,
 *  whatever it looks like. A mapping holds its elements in the order of the document.
 *
 *      yaml_value config;
 *      std::string sError;
 *      if (!parse(sText, config, sError)) { ... }
 *      if (config.find("port") != NULL) { ... }
 *      config.set("port", yaml_value::make_number(9999));
 *      sText = to_string(config);
 */
struct yaml_value {
  enum type_t { SCALAR, MAP, SEQUENCE };

  type_t type = SCALAR;
  std::string scalar;                                  // SCALAR: the value without quotes
  bool quoted = false;                                 // SCALAR: it was quoted, so it is a string, not a number
  std::vector<std::pair<std::string, yaml_value>> map; // MAP: in the order of the document
  std::vector<yaml_value> seq;                         // SEQUENCE

  bool is_scalar() const {
    return type == SCALAR;
  }
  bool is_map() const {
    return type == MAP;
  }
  bool is_sequence() const {
    return type == SEQUENCE;
  }
  // a scalar that says nothing: nothing after the colon, null, Null, NULL or ~ (not quoted) —
  // what a mapping that is not written out looks like
  bool is_null() const;

  // MAP: the element with the key, or NULL when there is none
  yaml_value *find(const std::string &sKey);
  const yaml_value *find(const std::string &sKey) const;

  // the node becomes a mapping (MAP): the element with the key is replaced, or appended
  void set(const std::string &sKey, const yaml_value &value);

  // MAP: remove the element; false when there is no such key
  bool remove(const std::string &sKey);

  // the scalar is an integer written without quotes: it is given, else false
  bool to_long_long(long long &nValue) const;

  static yaml_value make_map();
  static yaml_value make_sequence();
  // a string: it is written in double quotes, whatever it looks like
  static yaml_value make_string(const std::string &sText);
  // a number: it is written as it is
  static yaml_value make_number(long long nNumber);
};

// A document is read into plain values. False and sError (with the line) when the document
// can not be read — a key that is there already is an error too
bool parse(const std::string &sText, yaml_value &root, std::string &sError);

// The values as a document: every key and every string in double quotes, a number as it is,
// a mapping two spaces deeper than its key, an array on the lines of its key, nothing as {}
// or []. Read again, it gives the same values
std::string to_string(const yaml_value &root);

// the text as a double quoted scalar of YAML, with the escapes
std::string quote(const std::string &sValue);

} // namespace sea5kg

#endif // WSJCPP_YAML_H
