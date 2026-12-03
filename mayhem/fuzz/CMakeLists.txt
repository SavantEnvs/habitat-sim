# Wrapper project: builds upstream's src/ unchanged, then the fuzz harnesses and the oracle
# program on top of its `habitat_sim` library (the same way upstream's src/tests link).
cmake_minimum_required(VERSION 3.15)
project(habitat_sim_mayhem LANGUAGES C CXX)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../../src esp)

# Corrade (the containers/utility library under all of habitat-sim) passes a null pointer with a
# zero length to memcpy/memcmp in StringView/ArrayView by design; UBSan's nonnull-attribute check
# halts on that even in corrade-rc, the resource compiler run during the build. Relax only that
# one check, only on Corrade's own targets; ASan and the rest of UBSan stay on and halting.
function(hs_collect_targets dir out)
  get_property(t DIRECTORY ${dir} PROPERTY BUILDSYSTEM_TARGETS)
  get_property(subs DIRECTORY ${dir} PROPERTY SUBDIRECTORIES)
  foreach(s ${subs})
    hs_collect_targets(${s} st)
    list(APPEND t ${st})
  endforeach()
  set(${out} ${t} PARENT_SCOPE)
endfunction()
hs_collect_targets(${CMAKE_CURRENT_SOURCE_DIR}/../../src/deps/corrade corrade_targets)
foreach(t ${corrade_targets})
  get_target_property(tt ${t} TYPE)
  if(NOT tt STREQUAL "INTERFACE_LIBRARY" AND NOT tt STREQUAL "UTILITY")
    target_compile_options(${t} PRIVATE -fno-sanitize=nonnull-attribute)
  endif()
endforeach()

set(HS_SRC ${CMAKE_CURRENT_SOURCE_DIR}/../../src)
include_directories(${HS_SRC} ${HS_SRC}/deps ${HS_SRC}/deps/rapidjson/include
                    ${HS_SRC}/deps/tinyxml2 ${CMAKE_CURRENT_BINARY_DIR}/esp)

set(HS_FUZZERS fuzz_navmesh fuzz_urdf fuzz_mp3d_house fuzz_hm3d_semantic fuzz_semantic_json fuzz_gfx_replay
               fuzz_attributes_config fuzz_scene_dataset)

add_library(hs_standalone_main OBJECT ${HS_STANDALONE_FUZZ_MAIN})
set_source_files_properties(${HS_STANDALONE_FUZZ_MAIN} PROPERTIES LANGUAGE C)
# mayhem/lsan_off.cc (LeakSanitizer off at build time), linked into every binary.
add_library(hs_lsan_off OBJECT ${HS_LSAN_OFF})

separate_arguments(HS_ENGINE UNIX_COMMAND "${HS_LIB_FUZZING_ENGINE}")
foreach(f ${HS_FUZZERS})
  add_executable(${f} ${f}.cpp $<TARGET_OBJECTS:hs_lsan_off>)
  target_link_libraries(${f} PRIVATE habitat_sim)
  target_include_directories(${f} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../src ${CMAKE_CURRENT_BINARY_DIR}/esp)
  target_link_options(${f} PRIVATE ${HS_ENGINE})
  add_executable(${f}-standalone ${f}.cpp $<TARGET_OBJECTS:hs_standalone_main> $<TARGET_OBJECTS:hs_lsan_off>)
  target_link_libraries(${f}-standalone PRIVATE habitat_sim)
  target_include_directories(${f}-standalone PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../src ${CMAKE_CURRENT_BINARY_DIR}/esp)
endforeach()

add_executable(hs_oracle hs_oracle.cpp $<TARGET_OBJECTS:hs_lsan_off>)
target_link_libraries(hs_oracle PRIVATE habitat_sim)
target_include_directories(hs_oracle PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../src)

add_custom_target(hs_fuzzers ALL)
foreach(f ${HS_FUZZERS})
  add_dependencies(hs_fuzzers ${f} ${f}-standalone)
endforeach()
add_dependencies(hs_fuzzers hs_oracle)
