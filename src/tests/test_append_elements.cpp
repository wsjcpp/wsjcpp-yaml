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

#include <iostream>
#include <sea5kg_yaml.h>

int main() {
  sea5kg::yaml yml;
  yml.get_root()->set_element_value("p1", "val1");
  yml.get_root()->create_element_map("some");
  sea5kg::yaml_node *pSome = yml.get_root()->get_element("some");
  pSome->set_element_value("p2", "val2");
  pSome->create_element_map("sub-some");
  sea5kg::yaml_node *pSubSome = pSome->get_element("sub-some");
  pSubSome->set_element_value("p3", "val3");
  pSome->create_element_array("arr-some");
  sea5kg::yaml_node *pArrSome = pSome->get_element("arr-some");
  pArrSome->set_comment("some array here");
  pArrSome->append_element_value("1234"); // a string that looks like a number: it stays a string
  sea5kg::yaml_place_in_file placeInFile;
  sea5kg::yaml_node *pItemMap =
    new sea5kg::yaml_node(pArrSome, &yml, placeInFile, sea5kg::SEA5KG_YAML_NODE_MAP);
  pItemMap->set_comment("some comment for a map"); // why not work ????
  pArrSome->append_element(pItemMap);
  pItemMap->set_element_value("p4", "val4");
  pItemMap->set_element_value("p5", "val5");
  yml.get_root()->set_element_value("p6", "val6");

  int ret = 0;

  std::string sExpectedYaml = ""
                              "p1: val1\n"
                              "some:\n"
                              "  p2: val2\n"
                              "  sub-some:\n"
                              "    p3: val3\n"
                              "  arr-some: # some array here\n"
                              "    - \"1234\"\n" // written in quotes, so that it is read back as a string
                              "    - p4: val4\n"
                              "      p5: val5\n"
                              "p6: val6";

  std::string sSaved = yml.get_root()->toString();

  if (sSaved != sExpectedYaml) {
    std::cerr << "ERROR (1). Not equal. Expected: \n---\n"
              << sExpectedYaml << "\n---\n, but got \n---\n"
              << sSaved << "\n---\n"
              << std::endl;
    ret = -1;
  }

  std::string sError = "";
  std::string sSaved2 = "";
  std::string sExpectedYaml2 = sExpectedYaml + "\n";
  if (!yml.save_to_string(sSaved2, sError)) {
    std::cerr << "Error save: " << sError << std::endl;
    return -1;
  }

  if (sSaved2 != sExpectedYaml2) {
    std::cerr << "ERROR (2). Not equal. Expected: \n---\n"
              << sExpectedYaml2 << "\n---\n, but got \n---\n"
              << sSaved2 << "\n---\n"
              << std::endl;
    ret = -1;
  }

  return ret;
}