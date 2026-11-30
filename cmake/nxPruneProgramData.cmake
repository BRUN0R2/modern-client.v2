# SPDX-FileCopyrightText: 2026 Modern-Client.v2 contributors
# SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Rook-Plugin-Exception

cmake_minimum_required(VERSION 4.3)

if(NOT IS_DIRECTORY "${sourceData}" OR NOT IS_DIRECTORY "${programData}")
    message(FATAL_ERROR "Expected the repository's data/ and its generated copy")
endif()

# The copy step updates files in place. Prune files removed from the repository's data/.
file(GLOB_RECURSE copiedFiles LIST_DIRECTORIES false RELATIVE "${programData}" "${programData}/*")
foreach(file IN LISTS copiedFiles)
    if(NOT EXISTS "${sourceData}/${file}")
        file(REMOVE "${programData}/${file}")
        if(EXISTS "${programData}/${file}" OR IS_SYMLINK "${programData}/${file}")
            message(FATAL_ERROR "Could not remove stale program data: ${programData}/${file}")
        endif()
    endif()
endforeach()
