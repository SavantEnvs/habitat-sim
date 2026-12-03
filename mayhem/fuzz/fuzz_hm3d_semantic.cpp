// HM3D *.semantic.txt semantic annotation: esp::scene::SemanticScene::loadHM3DHouse.
#include "hs_fuzz_common.h"
#include "esp/scene/SemanticScene.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  hsfuzz::init();
  std::string path = hsfuzz::writeInput(data, size, ".semantic.txt");
  try {
    esp::scene::SemanticScene scene;
    if (esp::scene::SemanticScene::loadHM3DHouse(path, scene)) {
      for (const auto& o : scene.objects())
        if (o) (void)o->id();
    }
  } catch (const std::exception&) {
  }
  return 0;
}
