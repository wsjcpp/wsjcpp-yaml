# sea5kg-yaml

[![Github Stars](https://img.shields.io/github/stars/sea5kg/sea5kg-yaml.svg?label=github%20%E2%98%85)](https://github.com/sea5kg/sea5kg-yaml) [![Github Stars](https://img.shields.io/github/contributors/sea5kg/sea5kg-yaml.svg)](https://github.com/sea5kg/sea5kg-yaml) [![Github Forks](https://img.shields.io/github/forks/sea5kg/sea5kg-yaml.svg?label=github%20forks)](https://github.com/sea5kg/sea5kg-yaml/network/members) [![sea5kg-yaml C++](https://img.shields.io/badge/C++-11-green.svg)](https://github.com/sea5kg/sea5kg-yaml) [![sea5kg-yaml C++](https://img.shields.io/badge/C++-17-green.svg)](https://github.com/sea5kg/sea5kg-yaml)

C++ YAML parser/reader and writer of *.yaml/*.yml files with keeping user formatting 

## Integrate to your c++ project

include files:

- src/sea5kg_yaml.cpp
- src/sea5kg_yaml.h

or just

```
$ wsjcpp install https://github.com/sea5kg/sea5kg-yaml:master
```

## Example usage:

In you main file configure logger:

```cpp

#include <string.h>
#include <iostream>
#include "sea5kg_yaml.h"

int main(int argc, char* argv[]) {
  std::string TAG = "MAIN";

  // now you can use wsjcpp::yaml
  sea5kg::yaml yaml;
  std::string sYaml =
    "# yaml content\n"
    "yaml1: nice format\n"
    "some-map: value1\n"
    "some-map2: value2\n"
    "some-array:\n"
    "  - test1 \n"
    "  - test2 \n"
    "some-am: # array + map element \n"
    "  - p1: v1 \n"
    "    p2: v2 \n"
    "  - p1: v3 \n"
    "    p2: v4 \n"
    "param2: 111\n";
  std::string sError;
  if (!yaml.load_from_string("my-local.yaml", sYaml, sError)) {
    yaml.throw_err(TAG, sError);
    return -1;
  }

  std::cout << "yaml is " << yaml["yaml1"].val_str() << std::endl;
  std::cout << "some-map is " << yaml["some-map"].val_str() << std::endl;
  std::cout << "some-map2 is " << yaml["some-map2"].val_str() << std::endl;
  std::cout << "some-array has " << std::to_string(yaml["some-array"].val_str()) << std::endl;
  std::cout << "some-array element 0 is " << yaml["some-array"][0].val_str() << std::endl;
  std::cout << "some-array element 1 is " << yaml["some-array"][1].val_str() << std::endl;
  std::cout << "some-am has " << std::to_string(yaml["some-am"].size()) << std::endl;
  std::cout << "some-am is array: " << (yaml["some-am"].is_array() ? "yes" : "no") << std::endl;
  std::cout << "some-am has comment " << yaml["some-am"].comment() << std::endl;
  std::cout << "some-am element 0 : p1 is  " << yaml["some-am"][0]["p1"].val_str() << std::endl;
  std::cout << "some-am element 0 : p2 is  " << yaml["some-am"][0]["p2"].val_str() << std::endl;
  std::cout << "some-am element 1 : p1 is  " << yaml["some-am"][1]["p1"].val_str() << std::endl;
  std::cout << "some-am element 1 : p2 is  " << yaml["some-am"][1]["p2"].val_str() << std::endl;

  return 0;
}
```

More examples:

- src/examples/example_iterate_array.cpp
- src/examples/example_operators.cpp


## a little doc:

### class methods (yaml)

**`yaml()`**

Just a constructor

**`void clear();`**

Clear all nodes: the document is an empty mapping afterwards

**`void set_logger(yaml_logger *pLog);`**

The library prints nothing by default — not to stdout, not to stderr. A problem of a file is
said in `sError` (with the number of the line), and the parser does not throw. The few messages
the library has go to the logger set here, when there is one:

```cpp
class MyLogger : public wsjcpp::yaml_logger {
public:
  // yaml_logger
  virtual void err(const std::string &TAG, const std::string &sMessage) override {
    std::cerr << TAG << " [error] : " << sMessage << std::endl;
  };
  virtual void throw_err(const std::string &TAG, const std::string &sMessage) override {
    std::cerr << TAG << " [critical_error] : " << sMessage << std::endl;
    throw std::runtime_error(TAG + " [critical_error] : " + sMessage);
  };
  virtual void warn(const std::string &TAG, const std::string &sMessage) override {
    std::cerr << TAG << " [warn] : " << sMessage << std::endl;
  };
  virtual void info(const std::string &TAG, const std::string &sMessage) override {
    std::cout << TAG << " [info] : " << sMessage << std::endl;
  };
};

MyLogger *pLogger = new MyLogger();
yaml yaml;
yaml.set_logger(pLogger);
```

**`bool load_from_file(const std::string &sFileName, std::string &sError);`**

load yaml from file

Will retrun:
- `true` - success 
- `false` - failed (information about error will be in sError)

**`bool save_to_file(const std::string &sFileName, std::string &sError);`**

save yaml to file

Will retrun:
- `true` - success 
- `false` - failed (information about error will be in sError)

**`bool load_from_string(const std::string &sBufferName, const std::string &sBuffer, std::string &sError);`**

load yaml from string

**`bool save_to_string(std::string &sBuffer, std::string &sError);`**

save yaml to string

sBuffer - here will be result.

Will retrun:
- `true` - success 
- `false` - failed (information about error will be in sError)

**`yaml_node *get_root();`**

return root node

**`yaml_cursor get_cursor() const;`**

return cursor (for walk by yaml tree)

**`yaml_cursor find_array_element_where_has(const std::string &sKey, const std::string &sValue) const;`**

Search a root array just as `get_cursor().find_array_element_where_has(sKey, sValue)` does.

**`yaml_cursor operator[](int idx) const;`**

return cursor if current element is array else will be error

**`yaml_cursor operator[](const std::string &sName) const;`**

return cursor if current element is map else will be error

#### Static methods (yaml)

**`bool readTextFile(const std::string &sFilename, std::string &sOutputContent, std::string &sError);`**

static method. Just read text file

Will retrun:
- `true` - success 
- `false` - failed (information about error will be in sError)

**`bool writeFile(const std::string &sFilename, const std::string &sContent);`**

static method. Just write text to file

Will retrun:
- `true` - success 
- `false` - failed 

**`static std::string& ltrim(std::string& str, const std::string& chars = "\t\n\v\f\r ");`**

static method. left trim

**`static std::string& rtrim(std::string& str, const std::string& chars = "\t\n\v\f\r ");`**

static method. right trim

**`static std::string& trim(std::string& str, const std::string& chars = "\t\n\v\f\r ");`**

static method. left and right trim

**`static std::string toLower(const std::string &str);`**

static method. to lower characters (will be work only for latin coding)

#### methods for logging (yaml)

**`void err(const std::string &TAG, const std::string &sMessage);`**

goes to the logger set with `set_logger`; without one nothing happens

**`void throw_err(const std::string &TAG, const std::string &sMessage);`**

without a logger it throws `std::runtime_error` (and prints nothing); with a logger the logger
decides — its `throw_err` is called instead

**`void warn(const std::string &TAG, const std::string &sMessage);`**

goes to the logger set with `set_logger`; without one nothing happens

**`void info(const std::string &TAG, const std::string &sMessage);`**

goes to the logger set with `set_logger`; without one nothing happens


### class method (yaml_cursor)

yaml_cursor - keep a pointer to node ()


**`bool is_null() const;`**

return `true` if node is null or undefined


**`bool is_undefined() const;`**

return `true` if node is undefined.
It's possible if definintion in yaml without value like a `some: ` - undefined node

**`bool is_value() const;`**

return `true` if node is a simple type with a value

**`bool is_int() const;`**, **`bool is_float() const;`**, **`bool is_bool() const;`**, **`bool is_string() const;`**

what the text of the value is: an integer written without quotes, a number with a point or an
exponent, `yes` / `no` / `on` / `off` / `true` / `false`, or a string — a value that is none of
the others. A quoted text is a string, whatever it looks like; null is none of them. The
getters take what they say: `val_int()`, `val_float()`, `val_double()` and `val_bool()` throw on a
value of another kind

**`bool is_array() const;`**

return `true` if node is a array

**`size_t size() const;`**

return size of array if node is a array

**`yaml_cursor find_array_element_where_has(const std::string &sKey, const std::string &sValue) const;`**

Find the first mapping in an array with the given key and exact scalar text. Quotes are
ignored. Missing keys, null values and collections are skipped. A miss or a lookup outside
an array returns a null cursor and leaves the document unchanged.

```cpp
sea5kg::yaml_cursor file = yaml["files"].find_array_element_where_has("filepath", "src/main.cpp");
if (!file.is_null()) {
  file["version"] = 3;
}
```

**`bool is_map() const;`**

return `true` if node is map

**`std::vector<std::string> keys() const;`**

return list of keys if node is map

**`bool has_key(const std::string &sKey) const;`**

return true if node is map and key exists

**`std::string comment();`**

return user comment or empty for node

**`yaml_cursor &comment(const std::string& sComment);`**

set new comment

**`std::string val_str();`**

return value as string

example: `yaml["some"].val_str()`

**`yaml_cursor &val(const std::string &sValue);`**

set new string value

**`yaml_cursor &val(const char *sValue);`**

set new string value

**`int val_int();`**

return value as integer (`is_int()`), 0 if node is null

**`yaml_cursor &val(int nValue);`**

set new integer value

**`bool val_bool();`**

return value as boolean: `yes`, `true`, `on` are true, `no`, `false`, `off` are false

**`yaml_cursor &val(bool bValue);`**

set new boolean value

**`yaml_node *node();`**

return pointer to node

**`std::string get_current_node_path();`**

the way from the root of the document to the node the cursor is on: the names of the mappings
through a slash, an item of an array as `[index]` — `server/ports[1]`, `list[3]/name`. Nothing
for the root, and for an element that is not there

**`yaml_cursor operator[](int idx) const;`**

return node by index if current node is array

example: `yaml["somearr"][0]`

**`yaml_cursor operator[](const std::string &sName) const;`**

return node by index if current node is map

example: `yaml["some_map"]["el1"]`

An element that is not there yet gives a cursor that names it, and nothing is made until a
value is set through it (closes #40):

```cpp
yaml["n1"].val("n0");        // n1: n0  - the element is added to the document
yaml["m"]["n1"].val("n0");   // m:      - the mapping m is made on the way
                             //   n1: n0
yaml["arr"][0].val("n0");    // arr:    - and the array
                             //   - n0
```

Until then the cursor is null (`is_null()`), as it always was for an element that is not there.
A value set through the cursor is written the way `set_value` writes it: a string in quotes
when it looks like something else (`yaml["n"].val("1234")` writes `n: "1234"`), a number or a
boolean set as what it is is written as it is (`yaml["n"].val(1234)` writes `n: 1234`)

### the nodes (yaml_node)

A node is a value, a mapping, an array, or nothing yet (`is_undefined()`); the lines of the file
that hold nothing are nodes too (`is_empty()`) — the library keeps them to write the file back as
it was. A node owns its children, so it can not be copied: `clone()` makes a deep copy.

**`bool set_element(const std::string &sName, yaml_node *pItem);`**

adds the element to the mapping — or replaces the element the mapping has under this name (it is
deleted), on its place; the element gets the name when it has none, and the mapping becomes its
parent. `has_element`, `get_element` and `find_element` go through an index of the mapping: a
document of 18000 elements is read in a fraction of a second and every element is found at once

**`yaml_node *find_element(const std::string &sName);`**

the element with the name, or `NULL` when there is none — and when the node is not a mapping
(`get_element` throws in both cases)

**`yaml_node *find_array_element_where_has(const std::string &sKey, const std::string &sValue);`**

The same lookup as on a cursor. Returns the matching mapping owned by the array, or `NULL`.

**`bool is_null();`**

a value that is not there: nothing after the colon, or `null`, `Null`, `NULL`, `~` without quotes

**`bool is_int64();`** and **`bool val_int64(long long &nValue);`**

the value is an integer written without quotes (it must fit in a `long long`); `val_int64` gives
it, or `0` and `false` when it is not one. `[]` and `{}` are read as an array and a mapping
without elements (`is_array()`, `is_map()`), not as a value

**`std::vector<yaml_node *> get_elements();`**

the children in the order of the document, without the lines that hold nothing

**`yaml_node *clone(yaml_node *pParent);`**

a deep copy of the node with its children, as a child of `pParent`

**`yaml_node *append_element_map();`** and **`yaml_node *append_element_array();`**

a new mapping (a new array) as the last item of an array

**`void set_value(const std::string &sValue, wsjcpp::yaml_quotes nQuotes = SEA5KG_YAML_QUOTES_NONE);`**

the value is written so that it is read back as this text: when it looks like a number, like
`null` or like a boolean (`yes`, `no`, `on`, `off`, `y`, `n` too — YAML 1.1), when it starts
with a sign of YAML (`-`, `?`, `:`, `[`, `{`, `#`, a quote …), or when it can not stand in a
plain scalar (a line break, a tab, `: `, ` #`, an empty text), it is written in double quotes.
The same for the name in `set_name`. `set_value_with_quotes(sValue, nQuotes)` writes the value
exactly with these quotes: the parser uses it, and `yaml_cursor::val(int)` and the like

### the layer of values (yaml_value)

A document as plain values — what a program works with, without the nodes, the comments and the
way the file was written:

```cpp
#include <sea5kg_yaml.h>

wsjcpp::yaml_value config;
std::string sError;
if (!wsjcpp::parse(sText, config, sError)) {
  std::cerr << "could not read the config: " << sError << std::endl; // with the line
}
const wsjcpp::yaml_value *pPort = config.find("port");
long long nPort = 0;
if (pPort != NULL && pPort->to_long_long(nPort)) {
  std::cout << "the port is " << nPort << std::endl;
}
config.set("port", wsjcpp::yaml_value::make_number(9999));
config.set("name", wsjcpp::yaml_value::make_string("1234")); // a string, whatever it looks like
std::string sText = wsjcpp::to_string(config); // "port": 9999 ... "name": "1234"
```

**`bool parse(const std::string &sText, yaml_value &root, std::string &sError);`**

the document is read into values; `false` and `sError` (with the line) when it can not be
read — a key that is there already is an error too. A scalar keeps its text without the quotes
(`scalar`), and `quoted` says that it was quoted: a string, whatever it looks like.
`is_null()` is a scalar that says nothing (nothing after the colon, `null`, `~`). A mapping is
`map` — the pairs of a key and a value, in the order of the document —, an array is `seq`.

**`yaml_value *find(const std::string &sKey);`**, **`void set(const std::string &sKey, const yaml_value &value);`**, **`bool remove(const std::string &sKey);`**

the element of a mapping (`NULL` when there is none; a `const` version too), replace it or
append it, remove it

**`bool to_long_long(long long &nValue) const;`**

the scalar is an integer written without quotes

**`static yaml_value make_map();`**, **`make_sequence();`**, **`make_string(const std::string &sText);`**, **`make_number(long long nNumber);`**

a new value: a mapping, an array, a string (written in double quotes), a number (written as
it is)

**`std::string to_string(const yaml_value &root);`**

the values as a document: every key and every string in double quotes, a number as it is, a
mapping two spaces deeper than its key, an array on the lines of its key, nothing as `{}` or
`[]`. Read again, it gives the same values

**`std::string quote(const std::string &sValue);`**

the text as a double quoted scalar, with the escapes

### the difference of two documents (diff, apply)

What changed between two documents — every element added, removed or changed, down to the
values, the mappings by their keys, the arrays item by item — and the changes made in the old
document, all of them or the ones a user picked (issue #21):

```cpp
sea5kg::yaml yaml0; // what was read at the start
sea5kg::parse(sText0, ...)
sea5kg::yaml yaml1; // the file changed on the disk: read again
sea5kg::parse(sText1, ...)

std::vector<sea5kg::yaml_change> vChanges = yaml1.diff(yaml0); // what changed from yaml0 to yaml1
for (size_t i = 0; i < vChanges.size(); i++) {
  std::cout << i << ") " << vChanges[i].to_string() << std::endl; // "~ server/ports[1]: 6379 -> 6380"
}
// the user picks the changes: 0 2 5 ...
yaml0.apply(vChanges[n]); // the change is made in the old document
```

**`std::vector<yaml_change> yaml::diff(const yaml &old, const yaml_diff_options &options) const;`**

the changes from `old` to `this`. A diff with an empty document is the whole document, added —
so a first reading is a diff too. The mappings are compared by their keys (the order of the keys
is not a change), the values as they are (`"1"` and `1` are not the same value, unless
`ignore_quotes`), the arrays item by item from the end to the beginning — so the changes can be
applied one by one and the places stay right. `yaml_diff_options`: `sequences_as_sets` (the
order of the items is not a change; what is added goes to the end), `sequence_key` (the items
of a sequence of mappings are known by this key — an id, a name — and are compared by it, not
by their place).

**`yaml_change`**: `kind` (`added`, `removed`, `changed`), `path` (`server/ports[1]`, the way to
the element in the new document), `to_string()` (`~ server/ports[1]: 6379 -> 6380`), and the
cursors into both documents: `before` — the element as it was, in the old document (nothing for
an added element); `after` — the element as it is, in the new document (nothing for a removed
one); `parent_in_new` — the mapping (the array) the change is in, in the new document. The
cursors are valid as long as the documents live and are not restructured.

**`bool yaml::apply(const yaml_change &change);`**, **`bool yaml::apply(const std::vector<yaml_change> &changes);`**

on the old document (`yaml0.apply(c)` for a change of `yaml1.diff(yaml0)`): the element is made,
changed or removed as the change says. The element is found by its way in the old document
(`steps_old`), not by the cursor — so the changes of one diff are applied in their order, all of
them or some of them, and after other changes were applied. A value is set on the element itself
(it keeps its comment and its place in the file); an element of another kind is replaced by a
copy of the new one, with the way it is written (the quotes, a block scalar, a collection in
brackets). An element that is not there is made, with the mappings (the arrays) on the way.

## What is read

The block structure of YAML: mappings and sequences by the indentation, keys of any text
(quoted too, or written as `? key` with `: value` on the next line), scalars plain, in single
and in double quotes with all the escapes, a scalar over several lines of the file. `---` and
`...` may stand around the document, and the document may be a mapping, an array or a scalar.

A collection in brackets (closes #17, #44): `ports: ["6379"]`, `expose: [5432, 6379]`,
`environment: {A: 1, "b c": [x, {d: e}]}`, nested as deep as it goes, with the scalars plain, in
single and in double quotes, and a mapping of one pair inside an array (`[a: 1, b: 2]`) — it is
an array (a mapping) with its elements, as the value of a key, as an item of an array, or as the
root of the document. It may go over several lines of the file, the way `yaml.dump` of PyYAML
writes a long one (`default_flow_style=True`): a line break is a space outside the scalars and
inside a plain one, a quoted scalar may be wrapped too, a comment may stand between the elements.
A key that is there already is an error (in brackets too), and every error of a file names its
line — a collection that is never closed names the line it begins on.

A block scalar (closes #6): `|` keeps the line breaks of the block, `>` folds them into spaces
(a blank line is a line break, a more indented line is kept as it is); `-` or `+` after it is the
chomping (without it one line break is kept at the end), a digit is the indentation of the block.
The values are the ones PyYAML reads in the same file. A block scalar is written back the way it
was written — until its value is set by code: then it is a double quoted scalar, like any value
with a line break in it. `is_block()` says whether a node is still a block scalar.

What is not read yet: a collection as a key (`? [a, b]`, `{[a]: 1}`); several documents in one
file.

## What is written

A document read from a file is written back the way it was written: the quotes of every scalar,
the comments and the spaces before their `#`, the empty lines, the markers `---` and `...`. A
value or a name made by code that would be read back as something else is written in double
quotes (see `set_value`), what was read as a plain `1234` stays a plain `1234`. A number or a
boolean set as what it is (`yaml["port"].val(9999)`, `val(true)`) is written as it is. The
indent of a node made by code is two spaces deeper than the node it is attached to with
`set_element`, `append_element`, `set_element_value` — a mapping made by hand and attached later
gets its indent there, and its elements too.

A collection in brackets that was read from the file is written back the way it was written —
`[ 1 , 2 ]` with its spaces, `["6379"]` with the quotes, over the same lines of the file — as
long as nothing in it is changed by code; as soon as an element is added, removed or changed (in
a collection inside it too), the collection is written the block way, like one made by code.
`is_flow()` says whether a node is still written in brackets, `flow_text()` is its text.

So what a program does with its file of settings goes right: read, change a value, add an
element, write — and read it again, write it again: the same text (`test_write_read_write`, over
every file of `fixed/`).

## Tests

The tests are in `src/tests` — every file `test_*.cpp` is a test of ctest:

```sh
$ ./build_simple.sh
```

`src/tests/data` holds the YAML files the library is measured on. `corpus/` is what does not
work yet: `test_corpus` reads every file of it and `oracle.py` compares the results with what
PyYAML reads in the same files (the level of every file may only go up). A file that works moves
to `fixed/`, where the test `test_fixed` of ctest checks it without any python. See
`src/tests/data/corpus/README.md`.
