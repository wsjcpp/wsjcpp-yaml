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

Official Source Code: https://github.com/sea5kg/sea5kg-yaml
*/

// The difference of two documents (issue #21): yaml1.diff(yaml0) gives the changes from yaml0
// to yaml1 — every element added, removed, changed, down to the values — with cursors into
// both documents; yaml0.apply(change) makes a change in the old document, by the way to the
// element, so the changes of one diff are applied one by one, all of them or the ones a user
// picked

#include <iostream>
#include <sea5kg_yaml.h>
#include <string>
#include <vector>

#include "helpers.h"

// the whole document as the library writes it
static std::string textOf(sea5kg::yaml &yaml) {
  std::string sText;
  std::string sError;
  if (!yaml.save_to_string(sText, sError)) {
    check(false, "could not write the document: " + sError);
    return "<not written>";
  }
  return sText;
}

static std::vector<std::string> lines(const std::vector<sea5kg::yaml_change> &vChanges) {
  std::vector<std::string> vRet;
  for (size_t i = 0; i < vChanges.size(); i++) {
    vRet.push_back(vChanges[i].to_string());
  }
  return vRet;
}

// two documents from their texts
static bool twoDocuments(const std::string &sOld, const std::string &sNew, sea5kg::yaml &oldDoc, sea5kg::yaml &newDoc) {
  bool bOk = loadYaml(oldDoc, sOld, "the old document");
  bOk = loadYaml(newDoc, sNew, "the new document") && bOk;
  return bOk;
}

static std::string shown(const std::vector<std::string> &vLines) {
  std::string sRet;
  for (size_t i = 0; i < vLines.size(); i++) {
    sRet += (i > 0 ? "\n" : "") + vLines[i];
  }
  return sRet;
}

int main() {
  // the same document: no changes
  {
    sea5kg::yaml oldDoc;
    sea5kg::yaml newDoc;
    if (twoDocuments("a: 1\nlist:\n  - x\n", "a: 1\nlist:\n  - x\n", oldDoc, newDoc)) {
      check(newDoc.diff(oldDoc).empty(), "the same document: no changes");
    }
  }

  // a first reading is a diff with nothing: everything is added
  {
    sea5kg::yaml oldDoc; // empty
    sea5kg::yaml newDoc;
    if (loadYaml(newDoc, "port: 9999\nserver:\n  host: localhost\nlist:\n  - a\n", "the new document")) {
      std::vector<sea5kg::yaml_change> vChanges = newDoc.diff(oldDoc);
      check(
        vChanges.size() == 1 && vChanges[0].kind == sea5kg::yaml_change_kind::added,
        "an empty old document: the whole document is one change, added"
      );
      check(
        vChanges.size() == 1 && vChanges[0].path.empty() &&
          vChanges[0].to_string() == "+ (the document): {port: 9999, server: {host: localhost}, list: [a]}",
        "the whole document as a change: " + (vChanges.empty() ? "<none>" : vChanges[0].to_string())
      );
      check(
        vChanges.size() == 1 && vChanges[0].after.node() == newDoc.get_root() && vChanges[0].before.is_null() &&
          vChanges[0].parent_in_new.is_null(),
        "the cursors of it: after — the root of the new document, before — nothing, no parent"
      );
      // and it is applied to the empty document: the old one becomes the new one
      bool bApplied = oldDoc.apply(vChanges);
      check(
        bApplied && textOf(oldDoc) == "port: 9999\nserver:\n  host: localhost\nlist:\n  - a\n",
        "applied to the empty document:\n" + textOf(oldDoc)
      );
    }
  }

  // values and mappings
  {
    sea5kg::yaml oldDoc;
    sea5kg::yaml newDoc;
    if (twoDocuments(
          "port: 9999\nhost: localhost\nold: 1\nserver:\n  host: a\n  port: 1\nquoted: \"1\"\n",
          "port: 10000\nserver:\n  port: 2\n  host: b\nquoted: 1\nnew:\n  x: 1\n",
          oldDoc,
          newDoc
        )) {
      std::vector<std::string> vLines = lines(newDoc.diff(oldDoc));
      check(
        vLines.size() == 7 && vLines[0] == "~ port: 9999 -> 10000" && vLines[1] == "- host: localhost" &&
          vLines[2] == "- old: 1" && vLines[3] == "~ server/host: a -> b" && vLines[4] == "~ server/port: 1 -> 2" &&
          vLines[5] == "~ quoted: \"1\" -> 1" && vLines[6] == "+ new: {x: 1}",
        "the changes of the values and the mappings:\n" + shown(vLines)
      );
      // the order of the keys is not a change (server/host and server/port were swapped); the quotes are
      std::vector<sea5kg::yaml_change> vChanges = newDoc.diff(oldDoc);
      check(
        vChanges.size() == 7 && vChanges[4].path == "server/port" &&
          vChanges[4].kind == sea5kg::yaml_change_kind::changed,
        "a value changed in a mapping: the way to it"
      );
      sea5kg::yaml_diff_options options;
      options.ignore_quotes = true;
      std::vector<sea5kg::yaml_change> vIgnore = newDoc.diff(oldDoc, options);
      check(vIgnore.size() == vChanges.size() - 1, "with ignore_quotes the quotes are not a change");
    }
  }

  // arrays: by the place of the items
  {
    sea5kg::yaml oldDoc;
    sea5kg::yaml newDoc;
    if (twoDocuments(
          "ports:\n  - 1\n  - 2\n  - 3\n  - 4\n", "ports:\n  - 1\n  - 9\n  - 3\n  - 4\n  - 5\n", oldDoc, newDoc
        )) {
      std::vector<std::string> vLines = lines(newDoc.diff(oldDoc));
      check(
        vLines.size() == 2 && vLines[0] == "+ ports[4]: 5" && vLines[1] == "~ ports[1]: 2 -> 9",
        "an item changed and an item added at the end:\n" + shown(vLines)
      );
      // the changes go from the end of the array to its beginning: the added one is first
      std::vector<sea5kg::yaml_change> vChanges = newDoc.diff(oldDoc);
      check(
        vChanges.size() == 2 && vChanges[0].kind == sea5kg::yaml_change_kind::added &&
          vChanges[1].kind == sea5kg::yaml_change_kind::changed,
        "from the end to the beginning"
      );
      check(
        vChanges.size() == 2 && vChanges[1].before.node() == oldDoc.get_root()->get_element("ports")->get_element(1) &&
          vChanges[1].after.node() == newDoc.get_root()->get_element("ports")->get_element(1) &&
          vChanges[1].parent_in_new.node() == newDoc.get_root()->get_element("ports"),
        "the cursors: before into the old document, after and the parent into the new one"
      );
    }
  }
  {
    // an item inserted in the middle: one change, the others are not moved
    sea5kg::yaml oldDoc;
    sea5kg::yaml newDoc;
    if (twoDocuments("l:\n  - a\n  - b\n  - c\n", "l:\n  - a\n  - x\n  - b\n  - c\n", oldDoc, newDoc)) {
      std::vector<std::string> vLines = lines(newDoc.diff(oldDoc));
      check(vLines.size() == 1 && vLines[0] == "+ l[1]: x", "an item inserted in the middle:\n" + shown(vLines));
    }
  }
  {
    // an item removed
    sea5kg::yaml oldDoc;
    sea5kg::yaml newDoc;
    if (twoDocuments("l:\n  - a\n  - b\n  - c\n", "l:\n  - a\n  - c\n", oldDoc, newDoc)) {
      std::vector<sea5kg::yaml_change> vChanges = newDoc.diff(oldDoc);
      check(
        vChanges.size() == 1 && vChanges[0].kind == sea5kg::yaml_change_kind::removed &&
          vChanges[0].to_string() == "- l[1]: b",
        "an item removed: " + shown(lines(vChanges))
      );
      check(
        vChanges.size() == 1 && vChanges[0].after.is_null() &&
          vChanges[0].before.node() == oldDoc.get_root()->get_element("l")->get_element(1) &&
          vChanges[0].parent_in_new.node() == newDoc.get_root()->get_element("l"),
        "a removed item: the cursor before is into the old document, there is no cursor after, the parent is in the "
        "new one"
      );
    }
  }
  {
    // several changes in one array, from the end to the beginning, and all of them applied
    sea5kg::yaml oldDoc;
    sea5kg::yaml newDoc;
    std::string sNew = "l:\n  - a\n  - x\n  - c\n  - d\n  - e\n";
    if (twoDocuments("l:\n  - a\n  - b\n  - c\n  - d\n", sNew, oldDoc, newDoc)) {
      std::vector<sea5kg::yaml_change> vChanges = newDoc.diff(oldDoc);
      std::vector<std::string> vLines = lines(vChanges);
      check(
        vLines.size() == 2 && vLines[0] == "+ l[4]: e" && vLines[1] == "~ l[1]: b -> x",
        "an item added at the end, an item changed:\n" + shown(vLines)
      );
      bool bApplied = oldDoc.apply(vChanges);
      check(
        bApplied && textOf(oldDoc) == sNew,
        "all the changes applied: the old document is the new one:\n" + textOf(oldDoc)
      );
    }
  }
  {
    // removed and added items in one array, applied all of them and in part
    sea5kg::yaml oldDoc;
    sea5kg::yaml newDoc;
    std::string sNew = "l:\n  - a\n  - x\n  - y\n  - d\n";
    if (twoDocuments("l:\n  - a\n  - b\n  - c\n  - d\n", sNew, oldDoc, newDoc)) {
      std::vector<sea5kg::yaml_change> vChanges = newDoc.diff(oldDoc);
      std::vector<std::string> vLines = lines(vChanges);
      check(
        vLines.size() == 2 && vLines[0] == "~ l[2]: c -> y" && vLines[1] == "~ l[1]: b -> x",
        "two items replaced by two items: two changes (paired as changed):\n" + shown(vLines)
      );
      bool bApplied = oldDoc.apply(vChanges);
      check(bApplied && textOf(oldDoc) == sNew, "applied:\n" + textOf(oldDoc));
      // two documents again: only the first change applied (the second is left as it was)
      sea5kg::yaml oldDoc2;
      loadYaml(oldDoc2, "l:\n  - a\n  - b\n  - c\n  - d\n", "the old document");
      bApplied = oldDoc2.apply(vChanges[0]);
      check(
        bApplied && textOf(oldDoc2) == "l:\n  - a\n  - b\n  - y\n  - d\n",
        "one of the changes applied:\n" + textOf(oldDoc2)
      );
    }
  }
  {
    // an insertion and a removal in one array: applied in part — the removal is skipped
    sea5kg::yaml oldDoc;
    sea5kg::yaml newDoc;
    if (twoDocuments("l:\n  - a\n  - b\n  - d\n", "l:\n  - a\n  - x\n  - y\n  - d\n", oldDoc, newDoc)) {
      std::vector<sea5kg::yaml_change> vChanges = newDoc.diff(oldDoc);
      std::vector<std::string> vLines = lines(vChanges);
      check(
        vLines.size() == 3, "an item removed, two items added: three changes (not as many to pair):\n" + shown(vLines)
      );
      // the changes from the end: added x at 1, added y at 2?, removed b at 1 — in some order
      size_t nApplied = 0;
      for (size_t i = 0; i < vChanges.size(); i++) {
        if (vChanges[i].kind == sea5kg::yaml_change_kind::added && oldDoc.apply(vChanges[i])) {
          nApplied++;
        }
      }
      check(
        nApplied == 2 && textOf(oldDoc) == "l:\n  - a\n  - x\n  - y\n  - b\n  - d\n",
        "only the additions applied (the removal is skipped):\n" + textOf(oldDoc)
      );
    }
  }

  // arrays as sets: the order is not a change
  {
    sea5kg::yaml oldDoc;
    sea5kg::yaml newDoc;
    if (twoDocuments("ignore:\n  - a\n  - b\n  - c\n", "ignore:\n  - c\n  - a\n  - b\n", oldDoc, newDoc)) {
      sea5kg::yaml_diff_options options;
      options.sequences_as_sets = true;
      check(
        newDoc.diff(oldDoc).empty() == false && newDoc.diff(oldDoc, options).empty(),
        "as sets: the order is not a change"
      );
      std::vector<std::string> vLines = lines(newDoc.diff(oldDoc));
      check(
        vLines.size() == 2 && vLines[0] == "- ignore[2]: c" && vLines[1] == "+ ignore[0]: c",
        "by their place: the order is a change:\n" + shown(vLines)
      );
    }
    sea5kg::yaml oldDoc2;
    sea5kg::yaml newDoc2;
    if (twoDocuments("ignore:\n  - a\n  - b\n", "ignore:\n  - b\n  - a\n  - c\n", oldDoc2, newDoc2)) {
      sea5kg::yaml_diff_options options;
      options.sequences_as_sets = true;
      std::vector<sea5kg::yaml_change> vChanges = newDoc2.diff(oldDoc2, options);
      std::vector<std::string> vLines = lines(vChanges);
      check(
        vLines.size() == 1 && vLines[0] == "+ ignore[2]: c" && vChanges[0].steps_old.back().n_index == -1,
        "as sets: one item is added, it goes to the end of the old array:\n" + shown(vLines)
      );
      bool bApplied = oldDoc2.apply(vChanges);
      check(bApplied && textOf(oldDoc2) == "ignore:\n  - a\n  - b\n  - c\n", "applied:\n" + textOf(oldDoc2));
    }
  }

  // the items of an array known by a key
  {
    sea5kg::yaml oldDoc;
    sea5kg::yaml newDoc;
    std::string sNew = "servers:\n  - name: a\n    port: 1\n  - name: b\n    port: 2\n  - name: c\n    port: 3\n";
    if (twoDocuments("servers:\n  - name: a\n    port: 1\n  - name: c\n    port: 3\n", sNew, oldDoc, newDoc)) {
      sea5kg::yaml_diff_options options;
      options.sequence_key = "name";
      std::vector<sea5kg::yaml_change> vChanges = newDoc.diff(oldDoc, options);
      std::vector<std::string> vLines = lines(vChanges);
      check(
        vLines.size() == 1 && vLines[0] == "+ servers[1]: {name: b, port: 2}",
        "an item inserted: one change, the others are not moved:\n" + shown(vLines)
      );
      // by their place it is the same here
      std::vector<std::string> vByPlace = lines(newDoc.diff(oldDoc));
      check(
        vByPlace.size() == 1 && vByPlace[0] == "+ servers[1]: {name: b, port: 2}",
        "by their place the same here:\n" + shown(vByPlace)
      );
      bool bApplied = oldDoc.apply(vChanges);
      check(bApplied && textOf(oldDoc) == sNew, "applied:\n" + textOf(oldDoc));
      // a value changed inside an item, and an item removed
      sea5kg::yaml oldDoc2;
      sea5kg::yaml newDoc2;
      std::string sNew2 = "servers:\n  - name: a\n    port: 10\n  - name: c\n    port: 3\n";
      if (twoDocuments(
            "servers:\n  - name: a\n    port: 1\n  - name: b\n    port: 2\n  - name: c\n    port: 3\n",
            sNew2,
            oldDoc2,
            newDoc2
          )) {
        std::vector<sea5kg::yaml_change> vChanges2 = newDoc2.diff(oldDoc2, options);
        std::vector<std::string> vLines2 = lines(vChanges2);
        check(
          vLines2.size() == 2 && vLines2[0] == "- servers[1]: {name: b, port: 2}" &&
            vLines2[1] == "~ servers[0]/port: 1 -> 10",
          "an item removed, a value changed inside another:\n" + shown(vLines2)
        );
        bool bOk = oldDoc2.apply(vChanges2);
        check(bOk && textOf(oldDoc2) == sNew2, "applied:\n" + textOf(oldDoc2));
      }
    }
  }

  // a value of another kind
  {
    sea5kg::yaml oldDoc;
    sea5kg::yaml newDoc;
    if (twoDocuments("a: 1\nb:\n  - x\n", "a:\n  x: 1\nb: text\n", oldDoc, newDoc)) {
      std::vector<std::string> vLines = lines(newDoc.diff(oldDoc));
      check(
        vLines.size() == 2 && vLines[0] == "~ a: 1 -> {x: 1}" && vLines[1] == "~ b: [x] -> text",
        "a scalar became a mapping, an array became a scalar:\n" + shown(vLines)
      );
      std::vector<sea5kg::yaml_change> vChanges = newDoc.diff(oldDoc);
      bool bOk = oldDoc.apply(vChanges);
      check(
        bOk && textOf(oldDoc) == "a:\n  x: 1\nb: text\n",
        "applied: the elements are replaced by copies of the new ones:\n" + textOf(oldDoc)
      );
    }
  }

  // the element of a change keeps its place in the file when only its value is set
  {
    sea5kg::yaml oldDoc;
    sea5kg::yaml newDoc;
    if (twoDocuments("port: 1 # the port\n", "port: 2\n", oldDoc, newDoc)) {
      std::vector<sea5kg::yaml_change> vChanges = newDoc.diff(oldDoc);
      sea5kg::yaml_cursor before = vChanges[0].before;
      oldDoc.apply(vChanges[0]);
      check(
        before.node() == oldDoc.get_root()->get_element("port") && before.val_str() == "2",
        "the cursor before still points to the element, and the element has the new value"
      );
      check(textOf(oldDoc) == "port: 2 # the port\n", "the comment of the element is kept:\n" + textOf(oldDoc));
    }
  }

  // insert_element
  {
    sea5kg::yaml doc;
    loadYaml(doc, "l:\n  - a\n  - c\n", "a document");
    sea5kg::yaml_node *pL = doc.get_root()->get_element("l");
    sea5kg::yaml_node *pB = pL->get_element(0)->clone(pL);
    pB->set_value("b");
    check(
      pL->insert_element(1, pB) && textOf(doc) == "l:\n  - a\n  - b\n  - c\n",
      "insert_element in the middle:\n" + textOf(doc)
    );
    sea5kg::yaml_node *pZ = pL->get_element(0)->clone(pL);
    pZ->set_value("z");
    check(
      pL->insert_element(3, pZ) && textOf(doc) == "l:\n  - a\n  - b\n  - c\n  - z\n",
      "insert_element at the end:\n" + textOf(doc)
    );
    sea5kg::yaml_node *pQ = pL->get_element(0)->clone(pL);
    check(!pL->insert_element(9, pQ), "insert_element beyond the end: false");
    delete pQ;
  }

  // a config like the one of a client: the workdirs, the servers, the patterns
  {
    sea5kg::yaml oldDoc;
    sea5kg::yaml newDoc;
    std::string sNew = ""
                       "\"workdirs\":\n"
                       "  \"/home/user/proj\":\n"
                       "    \"servers\":\n"
                       "      \"base\":\n"
                       "        \"port\": 10000\n"
                       "        \"host\": localhost\n"
                       "    \"ignore\":\n"
                       "      - \"*.log\"\n"
                       "      - \"*.tmp\"\n"
                       "  \"/home/user/other\":\n"
                       "    \"servers\": {}\n";
    if (twoDocuments(
          "\"workdirs\":\n"
          "  \"/home/user/proj\":\n"
          "    \"servers\":\n"
          "      \"base\":\n"
          "        \"port\": 9999\n"
          "        \"host\": localhost\n"
          "        \"tls_impl\": openssl\n"
          "    \"ignore\":\n"
          "      - \"*.log\"\n",
          sNew,
          oldDoc,
          newDoc
        )) {
      sea5kg::yaml_diff_options options;
      options.sequences_as_sets = true;
      std::vector<sea5kg::yaml_change> vChanges = newDoc.diff(oldDoc, options);
      std::vector<std::string> vLines = lines(vChanges);
      check(
        vLines.size() == 4 && vLines[0] == "~ workdirs/\"/home/user/proj\"/servers/base/port: 9999 -> 10000" &&
          vLines[1] == "- workdirs/\"/home/user/proj\"/servers/base/tls_impl: openssl" &&
          vLines[2] == "+ workdirs/\"/home/user/proj\"/ignore[1]: \"*.tmp\"" &&
          vLines[3] == "+ workdirs/\"/home/user/other\": {servers: {}}",
        "the changes of a config:\n" + shown(vLines)
      );
      bool bOk = oldDoc.apply(vChanges);
      check(bOk && textOf(oldDoc) == sNew, "all of them applied:\n" + textOf(oldDoc));
    }
  }

  return testResult();
}
