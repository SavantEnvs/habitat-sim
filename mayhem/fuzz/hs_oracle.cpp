// Known-answer checks over the same habitat-sim code the harnesses fuzz; test.sh compares
// this program's output against golden values. Built with the project's normal code.
//   hs_oracle navmesh <out.navmesh>   build a navmesh on a flat 10x10 floor, save, reload, path
//   hs_oracle urdf <file.urdf>        parse a URDF, print link/joint counts and root link name
//   hs_oracle replay <file.json>      read gfx-replay keyframes, print the keyframe count
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include "esp/core/Logging.h"
#include "esp/gfx/replay/Player.h"
#include "esp/metadata/URDFParser.h"
#include "esp/nav/PathFinder.h"

namespace {
class NullPlayer : public esp::gfx::replay::AbstractPlayerImplementation {
  esp::gfx::replay::NodeHandle loadAndCreateRenderAssetInstance(
      const esp::assets::AssetInfo&,
      const esp::assets::RenderAssetInstanceCreationInfo&) override { return nullptr; }
  void deleteAssetInstance(esp::gfx::replay::NodeHandle) override {}
  void deleteAssetInstances(const std::unordered_map<esp::gfx::replay::RenderAssetInstanceKey,
                                                     esp::gfx::replay::NodeHandle>&) override {}
  void setNodeTransform(esp::gfx::replay::NodeHandle, const Magnum::Vector3&,
                        const Magnum::Quaternion&) override {}
  void setNodeTransform(esp::gfx::replay::NodeHandle, const Magnum::Matrix4&) override {}
  Magnum::Matrix4 hackGetNodeTransform(esp::gfx::replay::NodeHandle) const override { return {}; }
};
}  // namespace

int main(int argc, char** argv) {
  esp::logging::LoggingContext ctx;
  if (argc < 3) return 2;
  if (!strcmp(argv[1], "navmesh")) {
    const float verts[] = {0, 0, 0, 10, 0, 0, 10, 0, 10, 0, 0, 10};
    const int tris[] = {0, 2, 1, 0, 3, 2};
    const float bmin[] = {0, -0.1f, 0}, bmax[] = {10, 0.1f, 10};
    esp::nav::NavMeshSettings s;
    s.setDefaults();
    esp::nav::PathFinder built;
    if (!built.build(s, verts, 4, tris, 2, bmin, bmax)) { puts("build failed"); return 1; }
    if (!built.saveNavMesh(argv[2])) { puts("save failed"); return 1; }
    esp::nav::PathFinder pf;
    if (!pf.loadNavMesh(argv[2])) { puts("load failed"); return 1; }
    esp::nav::ShortestPath sp;
    sp.requestedStart = Magnum::Vector3{1, 0, 1};
    sp.requestedEnd = Magnum::Vector3{7, 0, 9};
    bool found = pf.findPath(sp);
    printf("islands=%d found=%d dist=%.1f navigable_mid=%d navigable_out=%d\n",
           pf.numIslands(), found ? 1 : 0, sp.geodesicDistance,
           pf.isNavigable({5, 0, 5}) ? 1 : 0, pf.isNavigable({20, 0, 20}) ? 1 : 0);
    return 0;
  }
  if (!strcmp(argv[1], "urdf")) {
    esp::metadata::URDF::Parser parser;
    std::shared_ptr<esp::metadata::URDF::Model> model;
    if (!parser.parseURDF(argv[2], model) || !model) { puts("parse failed"); return 1; }
    printf("name=%s links=%zu joints=%zu roots=%zu\n", model->m_name.c_str(),
           model->m_links.size(), model->m_joints.size(), model->m_rootLinks.size());
    return 0;
  }
  if (!strcmp(argv[1], "replay")) {
    esp::gfx::replay::Player player(std::make_shared<NullPlayer>());
    player.readKeyframesFromFile(argv[2]);
    printf("keyframes=%d\n", player.getNumKeyframes());
    return 0;
  }
  return 2;
}
