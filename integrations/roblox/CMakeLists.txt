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
if(BUILD_TESTING)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  add_test(NAME roblox_rbx001_http_qualification
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/qualify.py"
      --gateway "$<TARGET_FILE:FortressRobloxGateway>"
      --library "$<TARGET_FILE:FortressEngine>")
  set_tests_properties(roblox_rbx001_http_qualification PROPERTIES TIMEOUT 120)
endif()
