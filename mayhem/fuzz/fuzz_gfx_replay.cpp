// gfx-replay keyframe JSON: esp::gfx::replay::Player::readKeyframesFromFile, then every
// keyframe applied with setKeyframeIndex. The player implementation is a stand-in for the
// renderer: like the real one, loading an asset whose file does not exist fails (nullptr).
#include <unistd.h>
#include <vector>
#include "hs_fuzz_common.h"
#include "esp/gfx/replay/Player.h"

namespace {
using esp::gfx::replay::NodeHandle;
struct Node { Magnum::Matrix4 t; };

class FakePlayer : public esp::gfx::replay::AbstractPlayerImplementation {
 public:
  ~FakePlayer() override { for (Node* n : nodes_) delete n; }
 private:
  NodeHandle loadAndCreateRenderAssetInstance(
      const esp::assets::AssetInfo& info,
      const esp::assets::RenderAssetInstanceCreationInfo&) override {
    if (info.filepath.empty() || access(info.filepath.c_str(), R_OK) != 0)
      return nullptr;
    Node* n = new Node{};
    nodes_.push_back(n);
    return reinterpret_cast<NodeHandle>(n);
  }
  void deleteAssetInstance(NodeHandle) override {}
  void deleteAssetInstances(
      const std::unordered_map<esp::gfx::replay::RenderAssetInstanceKey, NodeHandle>&) override {}
  void setNodeTransform(NodeHandle node, const Magnum::Vector3& tr,
                        const Magnum::Quaternion& rot) override {
    reinterpret_cast<Node*>(node)->t =
        Magnum::Matrix4::from(rot.toMatrix(), tr);
  }
  void setNodeTransform(NodeHandle node, const Magnum::Matrix4& m) override {
    reinterpret_cast<Node*>(node)->t = m;
  }
  Magnum::Matrix4 hackGetNodeTransform(NodeHandle node) const override {
    return reinterpret_cast<Node*>(node)->t;
  }
  std::vector<Node*> nodes_;
};
}  // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  hsfuzz::init();
  std::string path = hsfuzz::writeInput(data, size, ".replay.json");
  try {
    esp::gfx::replay::Player player(std::make_shared<FakePlayer>());
    player.readKeyframesFromFile(path);
    const int n = player.getNumKeyframes();
    for (int i = 0; i < n && i < 64; ++i) player.setKeyframeIndex(i);
    player.close();
  } catch (const std::exception&) {
  }
  return 0;
}
