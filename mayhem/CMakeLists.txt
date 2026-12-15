# Standalone build of PlotJuggler's Qt-free pj_datastore, plus the few module sources the other harnesses need,
# for fuzzing and for upstream's functional tests.
# The upstream root CMakeLists hard-requires Qt 6.12 and Conan; this wrapper provides the same targets
# the root provides to pj_datastore (plotjuggler_sdk::base, pj_internal_fmt) from cached sources and
# then adds the module unmodified.
cmake_minimum_required(VERSION 3.22)
project(pj_mayhem C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(PJ_SDK_SRC "" CACHE PATH "plotjuggler_sdk source tree")
option(PJ_MAYHEM_FUZZ "Build the fuzz harnesses" ON)
option(PJ_MAYHEM_TESTS "Build upstream's gtest suites for the fuzzed modules" OFF)

# The SDK's own tests/plugins are not needed; pj_datastore's tests are built below by this wrapper.
set(PJ_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(PJ_BUILD_PORTED_PLUGINS OFF CACHE BOOL "" FORCE)
set(PJ_BUILD_EXPERIMENTAL OFF CACHE BOOL "" FORCE)
set(PJ_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)
set(PJ_WARNING_FLAGS "")

add_subdirectory(${PJ_SDK_SRC} sdk EXCLUDE_FROM_ALL)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../pj_datastore pj_datastore)

get_filename_component(_a ${CMAKE_CURRENT_SOURCE_DIR}/.. ABSOLUTE)

# pj_scene2d_core's JPEG/PNG codecs. The full module also needs FFmpeg and the media-source stack; the codecs
# are two self-contained sources over turbojpeg and libpng (Debian's libturbojpeg0-dev ships no CMake config,
# so the library is located directly).
find_package(PNG REQUIRED)
find_path(TURBOJPEG_INCLUDE_DIR turbojpeg.h REQUIRED)
find_library(TURBOJPEG_LIBRARY turbojpeg REQUIRED)
set(_s2 ${_a}/pj_scene2D/core)
add_library(pj_scene2d_codecs STATIC ${_s2}/src/codecs.cpp ${_s2}/src/codec_pipeline.cpp)
target_include_directories(pj_scene2d_codecs PUBLIC ${_s2}/include PRIVATE ${TURBOJPEG_INCLUDE_DIR})
target_link_libraries(pj_scene2d_codecs PUBLIC plotjuggler_sdk::base PRIVATE ${TURBOJPEG_LIBRARY} PNG::PNG)

# pj_marketplace's archive admission. The pj_marketplace library also links Qt Widgets/Network; this compiles
# only the QtCore + libarchive sources the extraction path uses.
find_package(Qt6 REQUIRED COMPONENTS Core Gui Xml)
find_package(LibArchive REQUIRED)
find_package(glm REQUIRED)
find_package(nlohmann_json REQUIRED)
set(_m ${_a}/pj_marketplace)
add_library(pj_marketplace_archive STATIC
  ${_m}/src/core/ArchiveExtractor.cpp
  ${_m}/src/core/archive_limits.cpp
  ${_m}/src/core/Durability.cpp
  ${_m}/src/models/store_policy.cpp
  ${_m}/src/models/content_manifest.cpp
)
target_include_directories(pj_marketplace_archive PUBLIC ${_m}/include ${_m}/src/core)
target_link_libraries(pj_marketplace_archive PUBLIC plotjuggler_sdk::base Qt6::Core LibArchive::LibArchive)

# pj_scene3D's URDF parser: QtCore + QtXml sources, header-only glm.
set(_s ${_a}/pj_scene3D)
add_library(pj_urdf_parser STATIC ${_s}/widgets/src/urdf_parser.cpp ${_s}/widgets/src/urdf_package_resolver.cpp)
target_include_directories(pj_urdf_parser PUBLIC ${_s}/widgets/src ${_s}/core/include ${_a}/pj_runtime/include)
target_link_libraries(pj_urdf_parser PUBLIC Qt6::Core Qt6::Xml glm::glm)

# pj_app's layout-file readers: LayoutXml.cpp + the FanoutConfig it calls, over QtCore/QtGui/QtXml; the
# pj_plotting and pj_runtime headers it includes are header-only here.
add_library(pj_layout_xml STATIC ${_a}/pj_app/src/LayoutXml.cpp ${_a}/pj_app/src/FanoutConfig.cpp)
target_include_directories(pj_layout_xml PUBLIC ${_a}/pj_app/src ${_a}/pj_runtime/include
  ${_a}/pj_plotting/core/include)
target_link_libraries(pj_layout_xml PUBLIC Qt6::Core Qt6::Gui Qt6::Xml)

# pj_scripting's Luau engine, against Luau 0.747 (upstream's recipes/luau pin) prebuilt, uninstrumented,
# under /opt/toolchains/deps (Dockerfile). Same component graph as upstream's recipes/luau/LuauConfig.cmake.
set(PJ_LUAU_PREFIX "" CACHE PATH "Luau install prefix")
foreach(_c Common Ast Bytecode Compiler VM)
  add_library(Luau::${_c} STATIC IMPORTED)
  set_target_properties(Luau::${_c} PROPERTIES IMPORTED_LOCATION ${PJ_LUAU_PREFIX}/lib/libLuau.${_c}.a
    INTERFACE_INCLUDE_DIRECTORIES ${PJ_LUAU_PREFIX}/include)
endforeach()
set_property(TARGET Luau::Ast Luau::Bytecode Luau::VM APPEND PROPERTY INTERFACE_LINK_LIBRARIES Luau::Common)
set_property(TARGET Luau::Compiler APPEND PROPERTY INTERFACE_LINK_LIBRARIES Luau::Ast Luau::Bytecode)
set_property(TARGET Luau::VM APPEND PROPERTY INTERFACE_LINK_LIBRARIES m)
set(_sc ${_a}/pj_scripting)
add_library(pj_luau_engine STATIC ${_sc}/src/luau_engine.cpp ${_sc}/src/luau_int64.cpp)
target_include_directories(pj_luau_engine PUBLIC ${_sc}/include PRIVATE ${_sc}/src)
target_link_libraries(pj_luau_engine PUBLIC plotjuggler_sdk::base nlohmann_json::nlohmann_json
  PRIVATE Luau::VM Luau::Compiler)
# Upstream's pj_scripting_core: the Luau engine plus the whole-series marker engine (marker_engine.cpp, over the
# header-only pocketfft cached under /opt/toolchains/deps). The marker harness and the scripting tests link it.
find_path(PJ_POCKETFFT_INCLUDE_DIR pocketfft_hdronly.h REQUIRED)
add_library(pj_scripting_core STATIC ${_sc}/src/luau_engine.cpp ${_sc}/src/luau_int64.cpp
  ${_sc}/src/marker_engine.cpp)
target_include_directories(pj_scripting_core PUBLIC ${_sc}/include PRIVATE ${_sc}/src)
target_include_directories(pj_scripting_core SYSTEM PRIVATE ${PJ_POCKETFFT_INCLUDE_DIR})
target_compile_definitions(pj_scripting_core PRIVATE POCKETFFT_NO_MULTITHREADING)
target_link_libraries(pj_scripting_core PUBLIC plotjuggler_sdk::base nlohmann_json::nlohmann_json
  PRIVATE Luau::VM Luau::Compiler)

if(PJ_MAYHEM_FUZZ)
  # Each harness twice: with libFuzzer, and with the base's run-once driver as <name>-standalone.
  set(PJ_STANDALONE_MAIN "$ENV{STANDALONE_FUZZ_MAIN}" CACHE FILEPATH "LLVM StandaloneFuzzTargetMain.c")
  set(PJ_FUZZ_ENGINE "$ENV{LIB_FUZZING_ENGINE}" CACHE STRING "libFuzzer link flag")
  add_library(pj_standalone_main OBJECT ${PJ_STANDALONE_MAIN})
  set_source_files_properties(${PJ_STANDALONE_MAIN} PROPERTIES LANGUAGE C)
  add_library(pj_lsan_off OBJECT lsan_off.cc)
  separate_arguments(_eng UNIX_COMMAND "${PJ_FUZZ_ENGINE}")
  set(_libs_fuzz_arrow_ipc_import pj_datastore nanoarrow::nanoarrow nanoarrow::nanoarrow_ipc)
  set(_libs_fuzz_marker_topic_metadata ${_libs_fuzz_arrow_ipc_import})
  set(_libs_fuzz_plugin_archive_extract pj_marketplace_archive)
  set(_libs_fuzz_urdf_parser pj_urdf_parser)
  set(_libs_fuzz_image_codecs pj_scene2d_codecs)
  set(_libs_fuzz_layout_xml pj_layout_xml)
  set(_libs_fuzz_luau_filter_module pj_luau_engine)
  set(_libs_fuzz_marker_script pj_scripting_core)
  foreach(h fuzz_arrow_ipc_import fuzz_marker_topic_metadata fuzz_plugin_archive_extract fuzz_urdf_parser
            fuzz_image_codecs fuzz_layout_xml fuzz_luau_filter_module fuzz_marker_script)
    add_executable(${h} harnesses/${h}.cpp $<TARGET_OBJECTS:pj_lsan_off>)
    target_link_libraries(${h} PRIVATE ${_libs_${h}})
    target_link_options(${h} PRIVATE ${_eng})
    add_executable(${h}-standalone harnesses/${h}.cpp $<TARGET_OBJECTS:pj_lsan_off> $<TARGET_OBJECTS:pj_standalone_main>)
    target_link_libraries(${h}-standalone PRIVATE ${_libs_${h}})
  endforeach()
endif()

if(PJ_MAYHEM_TESTS)
  # Upstream's own gtest runners for every module a harness fuzzes, with the same source lists and test mains
  # upstream's pj_add_test_runner uses (cmake/PjTests.cmake). Not used: its backward-cpp crash handler (no Debian
  # package; it only prints stacks), so tests/crash_handler_selftest.cpp skips itself, as in upstream's sanitizer lanes.
  find_package(GTest REQUIRED)
  set(_mains ${_a}/cmake/test_mains)
  set(PJ_MAYHEM_TEST_RUNNERS "")
  macro(pj_mayhem_runner name main)
    add_executable(${name} ${ARGN} ${_mains}/pj_test_main_${main}.cpp)
    target_include_directories(${name} PRIVATE ${_mains})
    list(APPEND PJ_MAYHEM_TEST_RUNNERS ${name})
  endmacro()

  # pj_datastore: upstream's whole PJ_DATASTORE_TESTS list (pj_datastore/CMakeLists.txt), and its separate
  # concurrency executables. Not built: tests/chunk_test.cpp, which does not compile at this upstream commit (it calls
  # an undeclared make_col() at lines 1173-1211; its helper is makeCol). Upstream also leaves out
  # plugin_host_read/write_test (old ABI) and the sanitizer self-tests (sanitizer lanes only).
  set(_t ${_a}/pj_datastore/tests)
  pj_mayhem_runner(pj_datastore_tests plain
    ${_t}/crash_handler_selftest.cpp ${_t}/type_registry_test.cpp ${_t}/buffer_test.cpp
    ${_t}/column_buffer_test.cpp ${_t}/encoding_test.cpp ${_t}/topic_storage_test.cpp ${_t}/chunk_growth_test.cpp
    ${_t}/query_test.cpp ${_t}/series_reader_test.cpp ${_t}/engine_integration_test.cpp
    ${_t}/out_of_order_ingest_test.cpp ${_t}/incremental_engine_test.cpp ${_t}/array_expansion_test.cpp
    ${_t}/regression_test.cpp ${_t}/sequential_uid_test.cpp ${_t}/merge_test.cpp ${_t}/ordered_entries_test.cpp
    ${_t}/log_entries_test.cpp ${_t}/object_store_log_test.cpp ${_t}/object_store_test.cpp
    ${_t}/marker_topic_metadata_test.cpp ${_t}/resident_payload_pool_test.cpp ${_t}/object_merge_test.cpp
    ${_t}/clear_dataset_test.cpp ${_t}/plugin_data_host_object_test.cpp ${_t}/plugin_data_host_object_read_test.cpp
    ${_t}/plugin_data_host_catalog_v2_test.cpp ${_t}/plugin_host_dataset_test.cpp ${_t}/streaming_mirror_test.cpp
    ${_t}/ingest_type_coercion_test.cpp ${_t}/field_metadata_test.cpp ${_t}/sample_test.cpp
    ${_t}/data_processor_test.cpp ${_t}/processor_siso_adapter_test.cpp ${_t}/plugin_parser_object_write_test.cpp
    ${_t}/arrow_import_test.cpp ${_t}/arrow_stream_round_trip_test.cpp)
  target_link_libraries(pj_datastore_tests PRIVATE pj_datastore plotjuggler_sdk::plugin_sdk nanoarrow::nanoarrow
    nanoarrow::nanoarrow_ipc nlohmann_json::nlohmann_json GTest::gtest)
  foreach(_sep engine_concurrency_test engine_thread_safety_test)
    add_executable(${_sep} ${_t}/${_sep}.cpp)
    target_link_libraries(${_sep} PRIVATE pj_datastore GTest::gtest_main)
    list(APPEND PJ_MAYHEM_TEST_RUNNERS ${_sep})
  endforeach()

  # pj_scene2D's JPEG/PNG codec tests.
  pj_mayhem_runner(pj_scene2d_codec_tests plain ${_s2}/../tests/codecs_test.cpp ${_s2}/../tests/image_codecs_test.cpp)
  target_include_directories(pj_scene2d_codec_tests PRIVATE ${_s2}/../tests ${TURBOJPEG_INCLUDE_DIR})
  target_link_libraries(pj_scene2d_codec_tests PRIVATE pj_scene2d_codecs GTest::gtest ${TURBOJPEG_LIBRARY} PNG::PNG)

  # pj_scene3D's URDF parser and package resolver tests (upstream's pj_scene3d_widget_fixture_tests sources for
  # the two files the harness compiles).
  pj_mayhem_runner(pj_urdf_tests core
    ${_s}/widgets/tests/urdf_parser_test.cpp ${_s}/widgets/tests/urdf_package_resolver_test.cpp)
  target_compile_definitions(pj_urdf_tests PRIVATE PJ_SCENE3D_FIXTURES_DIR="${_s}/widgets/tests/fixtures")
  target_link_libraries(pj_urdf_tests PRIVATE pj_urdf_parser GTest::gtest)

  # pj_marketplace's content-manifest identity tests (no Qt, no network).
  pj_mayhem_runner(pj_content_manifest_tests plain ${_m}/tests/content_manifest_test.cpp)
  target_link_libraries(pj_content_manifest_tests PRIVATE pj_marketplace_archive GTest::gtest)

  # pj_marketplace's artifact-store tests: the extraction policy the archive harness fuzzes (expansion bomb, size,
  # file-count and depth caps, symlink/device/hardlink and path-traversal rejection), reached through
  # ArtifactStore -> ArchiveExtractor. Built over the QtCore-only store sources on top of pj_marketplace_archive;
  # upstream builds the file into pj_marketplace_tests, whose other files need Qt Widgets/Network.
  pj_mayhem_runner(pj_artifact_store_tests core ${_m}/tests/artifact_store_test.cpp
    ${_m}/src/core/ArtifactStore.cpp ${_m}/src/core/StoreLease.cpp ${_m}/src/core/StoreSession.cpp
    ${_m}/src/core/PlatformUtils.cpp ${_m}/src/models/generation_digest.cpp)
  target_link_libraries(pj_artifact_store_tests PRIVATE pj_marketplace_archive LibArchive::LibArchive GTest::gtest)

  # pj_app's layout-file and fanout tests, over the same two sources the harness compiles.
  pj_mayhem_runner(pj_layout_xml_tests core ${_a}/pj_app/tests/layout_xml_test.cpp
    ${_a}/pj_app/tests/fanout_config_test.cpp)
  target_link_libraries(pj_layout_xml_tests PRIVATE pj_layout_xml GTest::gtest)

  # pj_scripting's Luau engine, sandbox and watchdog tests (the sandbox test also runs the marker engine), over
  # pj_scripting_core.
  pj_mayhem_runner(pj_luau_tests core ${_sc}/tests/luau_engine_test.cpp ${_sc}/tests/luau_sandbox_test.cpp
    ${_sc}/tests/luau_watchdog_test.cpp)
  target_link_libraries(pj_luau_tests PRIVATE pj_scripting_core Qt6::Core GTest::gtest)

  # pj_scripting's whole-series marker engine tests, the oracle for fuzz_marker_script: upstream's separate
  # marker_engine_test executable (pj_scripting/CMakeLists.txt), linked as upstream links it.
  add_executable(marker_engine_test ${_sc}/tests/marker_engine_test.cpp)
  target_link_libraries(marker_engine_test PRIVATE pj_scripting_core GTest::gtest_main)
  list(APPEND PJ_MAYHEM_TEST_RUNNERS marker_engine_test)

  add_custom_target(pj_mayhem_tests DEPENDS ${PJ_MAYHEM_TEST_RUNNERS})
endif()
