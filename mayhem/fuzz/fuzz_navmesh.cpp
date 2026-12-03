// Binary .navmesh (Recast/Detour navmesh set, habitat's MSET/NavMeshSettings header):
// esp::nav::PathFinder::loadNavMesh, then the queries a loaded navmesh serves.
#include "hs_fuzz_common.h"
#include "esp/nav/PathFinder.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  hsfuzz::init();
  std::string path = hsfuzz::writeInput(data, size, ".navmesh");
  try {
    esp::nav::PathFinder pf;
    pf.seed(0);
    if (!pf.loadNavMesh(path) || !pf.isLoaded()) return 0;
    (void)pf.bounds();
    (void)pf.getNavigableArea();
    (void)pf.numIslands();
    Magnum::Vector3 a = pf.getRandomNavigablePoint();
    Magnum::Vector3 b = pf.getRandomNavigablePoint();
    esp::nav::ShortestPath sp;
    sp.requestedStart = a;
    sp.requestedEnd = b;
    pf.findPath(sp);
    (void)pf.snapPoint(a);
    (void)pf.islandRadius(a);
    (void)pf.isNavigable(b);
  } catch (const std::exception&) {
  }
  return 0;
}
