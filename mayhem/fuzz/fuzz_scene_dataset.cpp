// *.scene_dataset_config.json: a MetadataMediator (no renderer) loading the fuzzed dataset
// config — SceneDatasetAttributesManager and the nested stage/object/light/scene-instance/
// semantic config sections it parses — then the dataset queries.
#include <sys/stat.h>
#include "hs_fuzz_common.h"
#include "esp/metadata/MetadataMediator.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  hsfuzz::init();
  // Its own directory, so path globs in the config resolve against an (almost) empty dir.
  const char* tmp = getenv("TMPDIR");
  std::string dir = std::string(tmp && *tmp ? tmp : "/tmp") + "/hsfuzz-ds-" + std::to_string(getpid());
  mkdir(dir.c_str(), 0700);
  std::string path = dir + "/fuzz.scene_dataset_config.json";
  FILE* f = fopen(path.c_str(), "wb");
  if (!f) abort();
  if (size) fwrite(data, 1, size, f);
  fclose(f);
  try {
    esp::sim::SimulatorConfiguration cfg;
    cfg.createRenderer = false;
    cfg.enablePhysics = false;
    cfg.sceneDatasetConfigFile = path;
    auto mm = std::make_shared<esp::metadata::MetadataMediator>(cfg);
    (void)mm->getDatasetsOverview();
    (void)mm->getAllSceneInstanceHandles();
    (void)mm->getAllStageAttributesHandles();
  } catch (const std::exception&) {
  }
  return 0;
}
