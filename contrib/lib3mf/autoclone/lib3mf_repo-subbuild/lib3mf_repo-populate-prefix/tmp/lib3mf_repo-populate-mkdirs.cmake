# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION 3.5)

file(MAKE_DIRECTORY
  "/home/user/assimp/code/../contrib/lib3mf/autoclone/lib3mf_repo-src"
  "/home/user/assimp/code/../contrib/lib3mf/autoclone/lib3mf_repo-build"
  "/home/user/assimp/contrib/lib3mf/autoclone/lib3mf_repo-subbuild/lib3mf_repo-populate-prefix"
  "/home/user/assimp/contrib/lib3mf/autoclone/lib3mf_repo-subbuild/lib3mf_repo-populate-prefix/tmp"
  "/home/user/assimp/contrib/lib3mf/autoclone/lib3mf_repo-subbuild/lib3mf_repo-populate-prefix/src/lib3mf_repo-populate-stamp"
  "/home/user/assimp/contrib/lib3mf/autoclone/lib3mf_repo-subbuild/lib3mf_repo-populate-prefix/src"
  "/home/user/assimp/contrib/lib3mf/autoclone/lib3mf_repo-subbuild/lib3mf_repo-populate-prefix/src/lib3mf_repo-populate-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "/home/user/assimp/contrib/lib3mf/autoclone/lib3mf_repo-subbuild/lib3mf_repo-populate-prefix/src/lib3mf_repo-populate-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "/home/user/assimp/contrib/lib3mf/autoclone/lib3mf_repo-subbuild/lib3mf_repo-populate-prefix/src/lib3mf_repo-populate-stamp${cfgdir}") # cfgdir has leading slash
endif()
