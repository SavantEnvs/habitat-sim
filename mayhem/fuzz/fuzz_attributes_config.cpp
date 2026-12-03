// habitat-sim JSON configs, through the attributes managers of a MetadataMediator (no
// renderer): stage / object / articulated-object / lighting / physics / PBR / semantic /
// scene-instance configs. The first byte picks the manager (and the file suffix it expects),
// the rest is the file; parsed with createObjectFromJSONFile without registering, so no state
// carries over between inputs (a fresh mediator is built per input anyway).
#include "hs_fuzz_common.h"
#include "esp/metadata/MetadataMediator.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 1) return -1;
  hsfuzz::init();
  static const char* const kSuffix[] = {
      ".stage_config.json",   ".object_config.json",  ".ao_config.json",
      ".lighting_config.json", ".physics_config.json", ".pbr_config.json",
      ".semantic_config.json", ".scene_instance.json"};
  const unsigned which = data[0] % 8;
  std::string path = hsfuzz::writeInput(data + 1, size - 1, kSuffix[which]);
  try {
    esp::sim::SimulatorConfiguration cfg;
    cfg.createRenderer = false;
    cfg.enablePhysics = false;
    auto mm = std::make_shared<esp::metadata::MetadataMediator>(cfg);
    switch (which) {
      case 0: mm->getStageAttributesManager()->createObjectFromJSONFile(path, false); break;
      case 1: mm->getObjectAttributesManager()->createObjectFromJSONFile(path, false); break;
      case 2: mm->getAOAttributesManager()->createObjectFromJSONFile(path, false); break;
      case 3: mm->getLightLayoutAttributesManager()->createObjectFromJSONFile(path, false); break;
      case 4: mm->getPhysicsAttributesManager()->createObjectFromJSONFile(path, false); break;
      case 5: mm->getPbrShaderAttributesManager()->createObjectFromJSONFile(path, false); break;
      case 6: mm->getSemanticAttributesManager()->createObjectFromJSONFile(path, false); break;
      default: mm->getSceneInstanceAttributesManager()->createObjectFromJSONFile(path, false); break;
    }
  } catch (const std::exception&) {
  }
  return 0;
}
