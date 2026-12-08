# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION 3.28.3)

# Reject any attempt to use a toolchain file. We must not use one because
# we could be downloading it here. If the CMAKE_TOOLCHAIN_FILE environment
# variable is set, the cache variable will have been initialized from it.
unset(CMAKE_TOOLCHAIN_FILE CACHE)
unset(ENV{CMAKE_TOOLCHAIN_FILE})

# We name the project and the target for the ExternalProject_Add() call
# to something that will highlight to the user what we are working on if
# something goes wrong and an error message is produced.

project(lib3mf_repo-populate NONE)



include(ExternalProject)
ExternalProject_Add(lib3mf_repo-populate
                     "UPDATE_DISCONNECTED" "True" "DOWNLOAD_EXTRACT_TIMESTAMP" "FALSE" "EXTERNALPROJECT_INTERNAL_ARGUMENT_SEPARATOR" "URL" "https://github.com/3MFConsortium/lib3mf/archive/20c335489c69d15c64f3eaf1e15143b8176901f5.tar.gz" "URL_HASH" "SHA256=51fce5bbaae5f6009c6328f2548f5faf64cb5539e425b63693af32824ed90c2f" "PATCH_COMMAND" "/usr/bin/cmake" "-DSOURCE_FILE=<SOURCE_DIR>/Source/Model/Writer/v100/NMR_ResourceDependencySorter.cpp" "-P" "/home/user/assimp/code/../contrib/lib3mf/patches/lib3mf-algorithm.cmake"
                    SOURCE_DIR          "/home/user/assimp/code/../contrib/lib3mf/autoclone/lib3mf_repo-src"
                    BINARY_DIR          "/home/user/assimp/code/../contrib/lib3mf/autoclone/lib3mf_repo-build"
                    CONFIGURE_COMMAND   ""
                    BUILD_COMMAND       ""
                    INSTALL_COMMAND     ""
                    TEST_COMMAND        ""
                    USES_TERMINAL_DOWNLOAD  YES
                    USES_TERMINAL_UPDATE    YES
                    USES_TERMINAL_PATCH     YES
)


