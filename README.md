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

  // now you can use wsjcpp::WsjcppYaml
  wsjcpp::WsjcppYaml yaml;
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
  if (!yaml.loadFromString("my-local.yaml", sYaml, sError)) {
    yaml.throw_err(TAG, sError);
    return -1;
  }

  std::cout << "yaml is " << yaml["yaml1"].valStr() << std::endl;
  std::cout << "some-map is " << yaml["some-map"].valStr() << std::endl;
  std::cout << "some-map2 is " << yaml["some-map2"].valStr() << std::endl;
  std::cout << "some-array has " << std::to_string(yaml["some-array"].valStr()) << std::endl;
  std::cout << "some-array element 0 is " << yaml["some-array"][0].valStr() << std::endl;
  std::cout << "some-array element 1 is " << yaml["some-array"][1].valStr() << std::endl;
  std::cout << "some-am has " << std::to_string(yaml["some-am"].size()) << std::endl;
  std::cout << "some-am is array: " << (yaml["some-am"].isArray() ? "yes" : "no") << std::endl;
  std::cout << "some-am has comment " << yaml["some-am"].comment() << std::endl;
  std::cout << "some-am element 0 : p1 is  " << yaml["some-am"][0]["p1"].valStr() << std::endl;
  std::cout << "some-am element 0 : p2 is  " << yaml["some-am"][0]["p2"].valStr() << std::endl;
  std::cout << "some-am element 1 : p1 is  " << yaml["some-am"][1]["p1"].valStr() << std::endl;
  std::cout << "some-am element 1 : p2 is  " << yaml["some-am"][1]["p2"].valStr() << std::endl;

  return 0;
}
```

More examples:

- src/examples/example_iterate_array.cpp
- src/examples/example_operators.cpp


## a little doc:

### class methods (WsjcppYaml)

**`WsjcppYaml()`**

Just a constructor

**`void clear();`**

Clear all nodes: the document is an empty mapping afterwards

**`void set_logger(IWsjcppYamlLog *pLog);`**

The library prints nothing by default — not to stdout, not to stderr. A problem of a file is
said in `sError` (with the number of the line), and the parser does not throw. The few messages
the library has go to the logger set here, when there is one:

```cpp
class MyLogger : public wsjcpp::IWsjcppYamlLog {
public:
  // IWsjcppYamlLog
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
WsjcppYaml yaml;
yaml.set_logger(pLogger);
```

**`bool loadFromFile(const std::string &sFileName, std::string &sError);`**

load yaml from file

Will retrun:
- `true` - success 
- `false` - failed (information about error will be in sError)

**`bool saveToFile(const std::string &sFileName, std::string &sError);`**

save yaml to file

Will retrun:
- `true` - success 
- `false` - failed (information about error will be in sError)

**`bool loadFromString(const std::string &sBufferName, const std::string &sBuffer, std::string &sError);`**

load yaml from string

**`bool saveToString(std::string &sBuffer, std::string &sError);`**

save yaml to string

sBuffer - here will be result.

Will retrun:
- `true` - success 
- `false` - failed (information about error will be in sError)

**`WsjcppYamlNode *getRoot();`**

return root node

**`WsjcppYamlCursor getCursor() const;`**

return cursor (for walk by yaml tree)

**`WsjcppYamlCursor operator[](int idx) const;`**

return cursor if current element is array else will be error

**`WsjcppYamlCursor operator[](const std::string &sName) const;`**

return cursor if current element is map else will be error

#### Static methods (WsjcppYaml)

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

#### methods for logging (WsjcppYaml)

**`void err(const std::string &TAG, const std::string &sMessage);`**

goes to the logger set with `set_logger`; without one nothing happens

**`void throw_err(const std::string &TAG, const std::string &sMessage);`**

without a logger it throws `std::runtime_error` (and prints nothing); with a logger the logger
decides — its `throw_err` is called instead

**`void warn(const std::string &TAG, const std::string &sMessage);`**

goes to the logger set with `set_logger`; without one nothing happens

**`void info(const std::string &TAG, const std::string &sMessage);`**

goes to the logger set with `set_logger`; without one nothing happens


### class method (WsjcppYamlCursor)

WsjcppYamlCursor - keep a pointer to node ()


**`bool isNull() const;`**

return `true` if node is null or undefined


**`bool isUndefined() const;`**

return `true` if node is undefined.
It's possible if definintion in yaml without value like a `some: ` - undefined node

**`bool isValue() const;`**

return `true` if node is a simple type with a value

**`bool is_int() const;`**, **`bool is_float() const;`**, **`bool is_bool() const;`**, **`bool is_string() const;`**

what the text of the value is: an integer written without quotes, a number with a point or an
exponent, `yes` / `no` / `on` / `off` / `true` / `false`, or a string — a value that is none of
the others. A quoted text is a string, whatever it looks like; null is none of them. The
getters take what they say: `valInt()`, `valFloat()`, `valDouble()` and `valBool()` throw on a
value of another kind

**`bool isArray() const;`**

return `true` if node is a array

**`size_t size() const;`**

return size of array if node is a array

**`bool isMap() const;`**

return `true` if node is map

**`std::vector<std::string> keys() const;`**

return list of keys if node is map

**`bool hasKey(const std::string &sKey) const;`**

return true if node is map and key exists

**`std::string comment();`**

return user comment or empty for node

**`WsjcppYamlCursor &comment(const std::string& sComment);`**

set new comment

**`std::string valStr();`**

return value as string

example: `yaml["some"].valStr()`

**`WsjcppYamlCursor &val(const std::string &sValue);`**

set new string value

**`WsjcppYamlCursor &val(const char *sValue);`**

set new string value

**`int valInt();`**

return value as integer (`is_int()`), 0 if node is null

**`WsjcppYamlCursor &val(int nValue);`**

set new integer value

**`bool valBool();`**

return value as boolean: `yes`, `true`, `on` are true, `no`, `false`, `off` are false

**`WsjcppYamlCursor &val(bool bValue);`**

set new boolean value

**`WsjcppYamlNode *node();`**

return pointer to node

**`WsjcppYamlCursor operator[](int idx) const;`**

return node by index if current node is array

example: `yaml["somearr"][0]`

**`WsjcppYamlCursor operator[](const std::string &sName) const;`**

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

Until then the cursor is null (`isNull()`), as it always was for an element that is not there.
A value set through the cursor is written the way `setValue` writes it: a string in quotes
when it looks like something else (`yaml["n"].val("1234")` writes `n: "1234"`), a number or a
boolean set as what it is is written as it is (`yaml["n"].val(1234)` writes `n: 1234`)

### the nodes (WsjcppYamlNode)

A node is a value, a mapping, an array, or nothing yet (`isUndefined()`); the lines of the file
that hold nothing are nodes too (`isEmpty()`) — the library keeps them to write the file back as
it was. A node owns its children, so it can not be copied: `clone()` makes a deep copy.

**`bool setElement(const std::string &sName, WsjcppYamlNode *pItem);`**

adds the element to the mapping — or replaces the element the mapping has under this name (it is
deleted), on its place; the element gets the name when it has none, and the mapping becomes its
parent. `hasElement`, `getElement` and `find_element` go through an index of the mapping: a
document of 18000 elements is read in a fraction of a second and every element is found at once

**`WsjcppYamlNode *find_element(const std::string &sName);`**

the element with the name, or `NULL` when there is none — and when the node is not a mapping
(`getElement` throws in both cases)

**`bool is_null();`**

a value that is not there: nothing after the colon, or `null`, `Null`, `NULL`, `~` without quotes

**`bool is_int64();`** and **`bool val_int64(long long &nValue);`**

the value is an integer written without quotes (it must fit in a `long long`); `val_int64` gives
it, or `0` and `false` when it is not one. `[]` and `{}` are read as an array and a mapping
without elements (`isArray()`, `isMap()`), not as a value

**`std::vector<WsjcppYamlNode *> get_elements();`**

the children in the order of the document, without the lines that hold nothing

**`WsjcppYamlNode *clone(WsjcppYamlNode *pParent);`**

a deep copy of the node with its children, as a child of `pParent`

**`WsjcppYamlNode *append_element_map();`** and **`WsjcppYamlNode *append_element_array();`**

a new mapping (a new array) as the last item of an array

**`void setValue(const std::string &sValue, wsjcpp::WsjcppYamlQuotes nQuotes = WSJCPP_YAML_QUOTES_NONE);`**

the value is written so that it is read back as this text: when it looks like a number, like
`null` or like a boolean (`yes`, `no`, `on`, `off`, `y`, `n` too — YAML 1.1), when it starts
with a sign of YAML (`-`, `?`, `:`, `[`, `{`, `#`, a quote …), or when it can not stand in a
plain scalar (a line break, a tab, `: `, ` #`, an empty text), it is written in double quotes.
The same for the name in `setName`. `set_value_with_quotes(sValue, nQuotes)` writes the value
exactly with these quotes: the parser uses it, and `WsjcppYamlCursor::val(int)` and the like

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

## What is read

The block structure of YAML: mappings and sequences by the indentation, keys of any text
(quoted too, or written as `? key` with `: value` on the next line), scalars plain, in single
and in double quotes with all the escapes, a scalar over several lines of the file. `---` and
`...` may stand around the document, and the document may be a mapping, an array or a scalar.
What is not read yet: a block scalar (`|`, `>`), and a collection written in one line (`[a, b]`,
`{a: 1}`) is kept as the text of the value. A key that is there already is an error, and every
error of a file names its line.

## What is written

A document read from a file is written back the way it was written: the quotes of every scalar,
the comments and the spaces before their `#`, the empty lines, the markers `---` and `...`. A
value or a name made by code that would be read back as something else is written in double
quotes (see `setValue`), what was read as a plain `1234` stays a plain `1234`. A number or a
boolean set as what it is (`yaml["port"].val(9999)`, `val(true)`) is written as it is. The
indent of a node made by code is two spaces deeper than the node it is attached to with
`setElement`, `appendElement`, `setElementValue` — a mapping made by hand and attached later
gets its indent there, and its elements too.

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
