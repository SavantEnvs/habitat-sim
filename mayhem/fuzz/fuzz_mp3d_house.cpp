// Matterport3D .house semantic annotation text: esp::scene::SemanticScene::loadMp3dHouse.
#include "hs_fuzz_common.h"
#include "esp/scene/SemanticScene.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  hsfuzz::init();
  std::string path = hsfuzz::writeInput(data, size, ".house");
  try {
    esp::scene::SemanticScene scene;
    if (esp::scene::SemanticScene::loadMp3dHouse(path, scene)) {
      for (const auto& o : scene.objects())
        if (o) (void)o->id();
      for (const auto& r : scene.regions())
        if (r) (void)r->id();
    }
  } catch (const std::exception&) {
  }
  return 0;
}
