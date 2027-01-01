# CMake generated Testfile for 
# Source directory: C:/Users/L1F25BSAI0080/ECHO-SHIFT
# Build directory: C:/Users/L1F25BSAI0080/ECHO-SHIFT/build
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
if(CTEST_CONFIGURATION_TYPE MATCHES "^([Dd][Ee][Bb][Uu][Gg])$")
  add_test("solve" "C:/Users/L1F25BSAI0080/ECHO-SHIFT/build/Debug/solve.exe")
  set_tests_properties("solve" PROPERTIES  WORKING_DIRECTORY "C:/Users/L1F25BSAI0080/ECHO-SHIFT" _CMAKE_TEST_BUILD_DEPENDS "C:/Users/L1F25BSAI0080/ECHO-SHIFT/build/Debug/solve.exe" _BACKTRACE_TRIPLES "C:/Users/L1F25BSAI0080/ECHO-SHIFT/CMakeLists.txt;22;add_test;C:/Users/L1F25BSAI0080/ECHO-SHIFT/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
  add_test("solve" "C:/Users/L1F25BSAI0080/ECHO-SHIFT/build/Release/solve.exe")
  set_tests_properties("solve" PROPERTIES  WORKING_DIRECTORY "C:/Users/L1F25BSAI0080/ECHO-SHIFT" _CMAKE_TEST_BUILD_DEPENDS "C:/Users/L1F25BSAI0080/ECHO-SHIFT/build/Release/solve.exe" _BACKTRACE_TRIPLES "C:/Users/L1F25BSAI0080/ECHO-SHIFT/CMakeLists.txt;22;add_test;C:/Users/L1F25BSAI0080/ECHO-SHIFT/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Mm][Ii][Nn][Ss][Ii][Zz][Ee][Rr][Ee][Ll])$")
  add_test("solve" "C:/Users/L1F25BSAI0080/ECHO-SHIFT/build/MinSizeRel/solve.exe")
  set_tests_properties("solve" PROPERTIES  WORKING_DIRECTORY "C:/Users/L1F25BSAI0080/ECHO-SHIFT" _CMAKE_TEST_BUILD_DEPENDS "C:/Users/L1F25BSAI0080/ECHO-SHIFT/build/MinSizeRel/solve.exe" _BACKTRACE_TRIPLES "C:/Users/L1F25BSAI0080/ECHO-SHIFT/CMakeLists.txt;22;add_test;C:/Users/L1F25BSAI0080/ECHO-SHIFT/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Rr][Ee][Ll][Ww][Ii][Tt][Hh][Dd][Ee][Bb][Ii][Nn][Ff][Oo])$")
  add_test("solve" "C:/Users/L1F25BSAI0080/ECHO-SHIFT/build/RelWithDebInfo/solve.exe")
  set_tests_properties("solve" PROPERTIES  WORKING_DIRECTORY "C:/Users/L1F25BSAI0080/ECHO-SHIFT" _CMAKE_TEST_BUILD_DEPENDS "C:/Users/L1F25BSAI0080/ECHO-SHIFT/build/RelWithDebInfo/solve.exe" _BACKTRACE_TRIPLES "C:/Users/L1F25BSAI0080/ECHO-SHIFT/CMakeLists.txt;22;add_test;C:/Users/L1F25BSAI0080/ECHO-SHIFT/CMakeLists.txt;0;")
else()
  add_test("solve" NOT_AVAILABLE)
endif()
subdirs("_deps/sfml-build")
