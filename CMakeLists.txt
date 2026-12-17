cmake_minimum_required(VERSION 3.20)

project(drmtap-screenshot VERSION 0.1.0 LANGUAGES C)

# This is a small system utility; default to /usr unless the caller explicitly
# chose another prefix with -DCMAKE_INSTALL_PREFIX=...
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
  set(CMAKE_INSTALL_PREFIX "/usr" CACHE PATH "Install prefix" FORCE)
endif()

include(GNUInstallDirs)
include(CTest)

find_package(PkgConfig REQUIRED)
pkg_check_modules(DRMTAP REQUIRED IMPORTED_TARGET "libdrmtap>=0.6.0")

add_executable(drmtap-screenshot
  src/main.c
  src/pixel.c
)
target_compile_features(drmtap-screenshot PRIVATE c_std_11)
target_compile_definitions(drmtap-screenshot PRIVATE
  DRMTAP_SCREENSHOT_VERSION="${PROJECT_VERSION}"
)
target_link_libraries(drmtap-screenshot PRIVATE PkgConfig::DRMTAP)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(drmtap-screenshot PRIVATE -Wall -Wextra -Wpedantic)
endif()

install(TARGETS drmtap-screenshot
  RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
)
install(FILES man/drmtap-screenshot.1
  DESTINATION "${CMAKE_INSTALL_MANDIR}/man1"
)
install(FILES
  README.md
  README.zh.md
  LICENSE
  THIRD_PARTY_NOTICES.md
  DESTINATION "${CMAKE_INSTALL_DOCDIR}"
)

if(BUILD_TESTING)
  add_executable(test-pixel
    tests/test_pixel.c
    src/pixel.c
  )
  target_compile_features(test-pixel PRIVATE c_std_11)
  target_include_directories(test-pixel PRIVATE src)
  target_link_libraries(test-pixel PRIVATE PkgConfig::DRMTAP)
  if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(test-pixel PRIVATE -Wall -Wextra -Wpedantic)
  endif()
  add_test(NAME pixel COMMAND test-pixel)
endif()
