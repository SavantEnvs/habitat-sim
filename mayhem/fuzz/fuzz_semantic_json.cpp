// Gibson / Replica semantic JSON: esp::scene::SemanticScene::loadGibsonHouse or
// loadReplicaHouse; the first byte picks the loader, the rest is the file.
#include "hs_fuzz_common.h"
#include "esp/scene/SemanticScene.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 1) return -1;
  hsfuzz::init();
  const bool replica = data[0] & 1;
  std::string path = hsfuzz::writeInput(data + 1, size - 1, ".json");
  try {
    esp::scene::SemanticScene scene;
    bool ok = replica ? esp::scene::SemanticScene::loadReplicaHouse(path, scene)
                      : esp::scene::SemanticScene::loadGibsonHouse(path, scene);
    if (ok) {
      for (const auto& o : scene.objects())
        if (o) (void)o->id();
    }
  } catch (const std::exception&) {
  }
  return 0;
}
