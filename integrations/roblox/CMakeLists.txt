# Opt-in by the root build; no new dependencies for existing consumers.
add_executable(FortressRobloxGateway gateway/gateway.cpp)
target_compile_features(FortressRobloxGateway PRIVATE cxx_std_17)
target_link_libraries(FortressRobloxGateway PRIVATE FortressEngine)
# Place the executable beside the shared library (including multi-config MSVC).
set_target_properties(FortressRobloxGateway PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
if(WIN32)
  target_link_libraries(FortressRobloxGateway PRIVATE ws2_32)
endif()
if(MSVC)
  target_compile_options(FortressRobloxGateway PRIVATE /W4 /permissive-)
else()
  target_compile_options(FortressRobloxGateway PRIVATE -Wall -Wextra -Wpedantic)
endif()
option(FORTRESS_RBX002_TEST_FAULTS "Enable deliberate RBX-002 process crash qualification hooks (test builds only)" OFF)
if(FORTRESS_RBX002_TEST_FAULTS)
  target_compile_definitions(FortressRobloxGateway PRIVATE FORTRESS_RBX002_TEST_FAULTS)
  set(rbx2_fault_arg --crash-faults)
endif()
if(BUILD_TESTING)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  add_test(NAME roblox_rbx001_http_qualification
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/qualify.py"
      --gateway "$<TARGET_FILE:FortressRobloxGateway>"
      --library "$<TARGET_FILE:FortressEngine>")
  add_test(NAME roblox_rbx002_persistence_qualification
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/qualify_v2.py"
      --gateway "$<TARGET_FILE:FortressRobloxGateway>"
      --library "$<TARGET_FILE:FortressEngine>" ${rbx2_fault_arg})
  set_tests_properties(roblox_rbx001_http_qualification PROPERTIES TIMEOUT 120)
  set_tests_properties(roblox_rbx002_persistence_qualification PROPERTIES TIMEOUT 300)
endif()
