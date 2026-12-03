// URDF robot description XML: esp::metadata::URDF::Parser::parseURDF.
#include "hs_fuzz_common.h"
#include "esp/metadata/URDFParser.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  hsfuzz::init();
  std::string path = hsfuzz::writeInput(data, size, ".urdf");
  try {
    esp::metadata::URDF::Parser parser;
    std::shared_ptr<esp::metadata::URDF::Model> model;
    if (parser.parseURDF(path, model) && model) {
      (void)model->m_links.size();
      (void)model->m_joints.size();
    }
  } catch (const std::exception&) {
  }
  return 0;
}
