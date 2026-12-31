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

#ifndef SEA5KG_YAML_H
#define SEA5KG_YAML_H

#include <cstddef>
#include <iostream>
#include <map>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unordered_map>
#include <utility>
#include <vector>

#if defined(__CODEGEARC__) && !defined(_WIN64)
#define override
#endif

namespace sea5kg {

enum yaml_node_type {
  SEA5KG_YAML_NODE_UNDEFINED = 0,
  SEA5KG_YAML_NODE_EMPTY = 1,
  SEA5KG_YAML_NODE_ARRAY = 2,
  SEA5KG_YAML_NODE_MAP = 3,
  SEA5KG_YAML_NODE_VALUE = 4
};

enum yaml_quotes { SEA5KG_YAML_QUOTES_NONE, SEA5KG_YAML_QUOTES_DOUBLE, SEA5KG_YAML_QUOTES_SINGLE };

class yaml_place_in_file {
public:
  yaml_place_in_file();
  yaml_place_in_file(const std::string &sFilename, int line_number, const std::string &sLine);

  std::string get_filename() const;
  void set_filename(const std::string &sFilename);

  int get_line_number() const;
  void set_line_number(int line_number);

  std::string get_line() const;
  void set_line(const std::string &sLine);
  std::string get_for_log_format();

private:
  std::string m_filename;
  int m_line_number;
  std::string m_line;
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
  yaml_node(yaml_node *pParent, yaml_logger *pLog, const yaml_place_in_file &placeInFile, yaml_node_type nItemType);
  ~yaml_node();
  // the node owns its children: a copy would delete them twice — there is clone()
  yaml_node(const yaml_node &) = delete;
  yaml_node &operator=(const yaml_node &) = delete;
  yaml_node *get_parent();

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
  void set_name(const std::string &sName, yaml_quotes nNameQuotes = SEA5KG_YAML_QUOTES_NONE);
  std::string get_name();
  yaml_quotes get_name_quotes();

  bool is_empty();
  void do_empty();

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
  bool set_element(const std::string &sName, yaml_node *pItem);
  bool remove_element(const std::string &sName);
  std::vector<std::string> get_keys();

  bool set_element_value(
    const std::string &sName,
    const std::string &sValue,
    yaml_quotes nNameQuotes = SEA5KG_YAML_QUOTES_NONE,
    yaml_quotes nValueQuotes = SEA5KG_YAML_QUOTES_NONE
  );

  bool create_element_map(const std::string &sName, yaml_quotes nNameQuotes = SEA5KG_YAML_QUOTES_NONE);
  yaml_node *create_element_map();
  bool create_element_array(const std::string &sName, yaml_quotes nNameQuotes = SEA5KG_YAML_QUOTES_NONE);

  bool is_array();
  int get_length();
  yaml_node *get_element(int i);
  // The first mapping in the array whose sKey has the scalar text sValue, or NULL.
  // Missing keys, null values and collections do not match.
  yaml_node *find_array_element_where_has(const std::string &sKey, const std::string &sValue);
  bool append_element(yaml_node *pItem);
  // The item takes the place i among the items of the array (the lines that hold nothing are
  // not items); i equal to the number of the items puts it to the end. False when i is beyond
  bool insert_element(int i, yaml_node *pItem);
  bool append_element_value(const std::string &sValue, yaml_quotes nValueQuotes = SEA5KG_YAML_QUOTES_NONE);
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
  void set_value(const std::string &sValue, yaml_quotes nQuotes = SEA5KG_YAML_QUOTES_NONE);
  // The value is written exactly with these quotes, none chosen for it: for the parser of the
  // library (a value as it was written in the file, even when it looks like a number), and for
  // a number or a boolean set by code as what it is (yaml_cursor::val(int) and the like)
  void set_value_with_quotes(const std::string &sValue, yaml_quotes nQuotes);
  yaml_quotes get_value_quotes();

  // The node was read as a collection in brackets ('["6379"]', '{a: 1}', maybe over several
  // lines of the file): it is an array (a mapping) with its elements, and it is written back
  // the way it was written — as long as nothing in it is changed by code; then it is written
  // the block way, like a collection made by code
  bool is_flow() const {
    return m_bFlow && !m_bFlowDirty;
  }
  const std::string &flow_text() const {
    return m_sFlowText;
  }
  // For the parser of the library: the text of the collection in brackets the node was read as
  void set_flow_from_file(const std::string &sFlowText);

  // The node was read as a block scalar ('|', '>', with '-' or '+' and maybe an indentation
  // indicator): it is a value (with the line breaks of the block in it, or folded into spaces)
  // and it is written back the way it was written — as long as its value is not set by code;
  // then it is written as a double quoted scalar, like any value with a line break in it
  bool is_block() const {
    return m_bBlock;
  }
  // For the parser of the library: the header of the block scalar ('|', '>-', '|2+'…), the
  // lines of its block as they were in the file (joined with '\n') and the blank lines that
  // closed the block, as they were
  void set_block_from_file(const std::string &sHeader, const std::string &sBody, const std::string &sTrailing);

  std::string get_serialized_name();
  std::string toString(std::string sIndent = "");
  std::string get_node_type_as_string();

  std::string get_for_log_format();
  int get_node_last_indent();
  std::string get_string_node_last_indent();
  void set_node_indents(const std::vector<int> &vNodeIndents);
  int get_node_indent();

  int get_line_number() const;
  void set_line_number(int line_number);

private:
  void throw_error(const std::string &sError);
  void remove_last_char_new_line(std::string &sLine);
  bool ends_with_block_scalar();
  std::string escaping_string(const std::string &sVal);
  std::string single_quoted_string(const std::string &sVal);
  bool has_content(const std::string &sVal);
  bool has_objects();
  // the index of a map: the name of an element -> its place in m_vObjects (the lines that hold
  // nothing are not in it), kept by set_element, remove_element and set_name; rebuild_index makes
  // it anew
  void rebuild_index();
  // The node was not read from a file: it has no line of a file (a clone keeps the line of the
  // node it was made from)
  bool made_by_code() const {
    return m_placeInFile.get_line().empty();
  }
  // The indent of a node made by code: two spaces deeper than the node it was attached to
  // (set_element, append_element). The indents of a node read from a file were set by the parser
  // (m_b_indent_set), they are kept
  void default_indent();
  bool m_b_indent_set;
  // the collection in brackets the node was read as, and whether it was changed by code since
  // (then every collection in brackets it is a part of is changed too)
  void mark_flow_dirty();
  bool m_bFlow;
  bool m_bFlowDirty;
  std::string m_sFlowText;
  // the block scalar the node was read as (a value): its header and its lines as they were
  // written, or nothing when the value was set by code
  bool m_bBlock;
  std::string m_sBlockHeader;
  std::string m_sBlockBody;
  std::string m_sBlockTrailing;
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
  std::string m_comment;
  std::string m_sSpacesBeforeComment;
  int m_nNodeDiffIndent;
  std::string m_sNodeDiffIndent;
  int m_nNodeIndent;
};

class yaml_cursor {
public:
  yaml_cursor(yaml_node *current_node);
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
  // A cursor on the matching mapping, or a null cursor without a pending element.
  yaml_cursor find_array_element_where_has(const std::string &sKey, const std::string &sValue) const;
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
  yaml_node *node() const {
    return m_pCurrentNode;
  }

  // The way from the root of the document to the node: the names of the mappings through a
  // slash, an item of an array as [index] — 'server/ports[1]', 'list[3]/name'. Nothing for the
  // root, and for an element that is not there
  std::string get_current_node_path();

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
  void init_instance(yaml_node *pCurrentNode);
  // a cursor for the element sName of the mapping pParent (the item idx of the array pParent)
  // that is not there yet
  yaml_cursor pending_element(yaml_node *pParent, const std::string &sName) const;
  yaml_cursor pending_item(yaml_node *pParent, int idx) const;
  // The element that was not there yet is made in its parent: a mapping (bAsArray: an array),
  // or a value (node_for_value); it becomes the current node. The current node, when nothing
  // was pending
  yaml_node *make_pending(bool bAsArray);
  yaml_node *node_for_value();

  std::string TAG;
  yaml_node *m_pCurrentNode;
  bool m_bPending;
  yaml_node *m_pParentForNew;
  std::string m_sNameForNew;
  int m_nIndexForNew;
};

// ---------------------------------------------------------------------
// the difference of two documents (issue #21)

// How two sequences are compared
struct yaml_diff_options {
  // Without the order: an item that is in both sequences is not a change, wherever it stands
  // (a list of patterns, for example). What is added goes to the end of the old sequence
  bool sequences_as_sets = false;
  // The name of the key the items of a sequence of mappings are known by (an id, a name, a
  // path): the items are compared by it, not by their place, so an item inserted does not move
  // the others. Empty: the items are compared by their place
  std::string sequence_key;
  // '1' and "1" are the same value
  bool ignore_quotes = false;
};

enum class yaml_change_kind { added, removed, changed };

// One step of the way to an element: a key of a mapping, or the place of an item of an array
// (-1: the end of the array)
struct yaml_path_step {
  bool b_index = false;
  int n_index = -1;
  std::string s_key;
};

/*! \brief One change between two documents: what, where, and cursors into both documents
 *
 *  yaml1.diff(yaml0) gives the changes from yaml0 (the old document) to yaml1 (the new one):
 *  every element of the old document that is not in the new one (removed), every element of
 *  the new one that is not in the old one (added), every value that is another one (changed).
 *  The changes of one array go from its end to its beginning, so they can be applied one by
 *  one — all of them, or the ones a user picked — and the places stay right.
 *
 *  `before` is a cursor into the old document (the element as it was; a null cursor for an
 *  added element), `after` a cursor into the new one (the element as it is; a null cursor for
 *  a removed one), `parent_in_new` the mapping (the array) the change is in, in the new
 *  document. The cursors are valid as long as the documents live and are not restructured.
 *
 *  old.apply(change) makes the change in the old document: it goes to the element by its way
 *  (steps_old), not by the cursor, so it works after other changes were applied too.
 */
struct yaml_change {
  yaml_change_kind kind = yaml_change_kind::changed;
  std::string path;                      // 'server/ports[1]' — the way to the element in the new document
  std::vector<yaml_path_step> steps_old; // the way to the element in the old document
  std::vector<yaml_path_step> steps_new; // the way to the element in the new document
  yaml_cursor parent_in_new;
  yaml_cursor before;
  yaml_cursor after;

  // '~ server/ports[1]: 6379 -> 6380', '+ ignore[2]: *.log', '- workdirs/old'
  std::string to_string() const;
};

// The way to an element as text: the keys through a slash, an item of an array as [index]
std::string yaml_path_to_string(const std::vector<yaml_path_step> &vSteps);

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
  bool load_from_file(const std::string &sFileName, std::string &sError);
  bool save_to_file(const std::string &sFileName, std::string &sError);
  bool load_from_string(const std::string &sBufferName, const std::string &sBuffer, std::string &sError);
  bool save_to_string(std::string &sBuffer, std::string &sError);

  // The changes from the old document to this one (issue #21): what was added, removed,
  // changed — down to the values, the mappings by their keys, the arrays item by item (see
  // yaml_diff_options). A diff with an empty document is the whole document, added
  std::vector<yaml_change> diff(const yaml &old, const yaml_diff_options &options = yaml_diff_options()) const;
  // Makes a change of a diff (got from this.diff(...) inverted: the diff of the new document
  // against this one) in this document — the element is made, changed or removed, as the
  // change says. The element of a change is found by its way in this document, so the changes
  // of one diff can be applied one by one, in their order, all of them or some of them
  bool apply(const yaml_change &change);
  bool apply(const std::vector<yaml_change> &changes);
  yaml_node *get_root();
  yaml_node *get_root() const {
    return m_pRoot;
  }

  yaml_cursor get_cursor() const;
  yaml_cursor find_array_element_where_has(const std::string &sKey, const std::string &sValue) const;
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
  virtual void err(const std::string &TAG, const std::string &sMessage) override;
  virtual void throw_err(const std::string &TAG, const std::string &sMessage) override;
  virtual void warn(const std::string &TAG, const std::string &sMessage) override;
  virtual void info(const std::string &TAG, const std::string &sMessage) override;

private:
  std::string TAG;
  yaml_logger *m_pLog;

  // the document as it is written: a document that is an empty array is '[]', one written
  // as '{}' in the file is '{}' again (an empty document is nothing)
  std::string documentText();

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

#endif // SEA5KG_YAML_H
