# For CLion only: completion, navigation, and inspections for Elflord.
# The real build is still the DJGPP makefile. Building this target in CLion
# compiles every file as an error check, but does not produce ELFLORD.EXE.
cmake_minimum_required(VERSION 3.20)

# ---- Settings ---------------------------------------------------------------
set(DJGPP_INCLUDE "$ENV{HOME}/DOS/DJGPP/INCLUDE" CACHE PATH "DJGPP headers, including GRX20.H")
set(DJGPP_CROSS "/usr/local/djgpp/bin/i586-pc-msdosdjgpp-gcc" CACHE FILEPATH "Optional cross-compiler")
# -----------------------------------------------------------------------------

# Use the DJGPP cross-compiler if it is installed, otherwise the normal gcc.
if(EXISTS "${DJGPP_CROSS}")
    set(CMAKE_SYSTEM_NAME Generic)
    set(CMAKE_C_COMPILER "${DJGPP_CROSS}")
    set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
    set(USE_CROSS TRUE)
else()
    set(USE_CROSS FALSE)
endif()

project(elflord C)

if(NOT IS_DIRECTORY "${DJGPP_INCLUDE}")
    message(FATAL_ERROR "DJGPP headers not found: ${DJGPP_INCLUDE}")
endif()

set(SRC_DIR "${CMAKE_SOURCE_DIR}/SRC")
set(HDR_DIR "${SRC_DIR}/HEADERS")
file(GLOB SOURCES CONFIGURE_DEPENDS "${SRC_DIR}/*.[cC]")
file(GLOB HEADERS CONFIGURE_DEPENDS "${HDR_DIR}/*.[hH]" "${SRC_DIR}/*.[hH]")
if(NOT SOURCES)
    message(FATAL_ERROR "No C files found in ${SRC_DIR}")
endif()
set_source_files_properties(${SOURCES} PROPERTIES LANGUAGE C)

# DOS ignores filename case and Linux does not. Make lowercase links to the
# DJGPP headers so that <grx20.h> finds GRX20.H. Your files are not changed.
set(DOS_LINKS "${CMAKE_BINARY_DIR}/djgpp-include")
file(REMOVE_RECURSE "${DOS_LINKS}")
file(GLOB_RECURSE DOS_HEADERS RELATIVE "${DJGPP_INCLUDE}" "${DJGPP_INCLUDE}/*.[hH]")
foreach(h IN LISTS DOS_HEADERS)
    string(TOLOWER "${h}" low)
    get_filename_component(dir "${DOS_LINKS}/${low}" DIRECTORY)
    file(MAKE_DIRECTORY "${dir}")
    file(CREATE_LINK "${DJGPP_INCLUDE}/${h}" "${DOS_LINKS}/${low}" SYMBOLIC)
endforeach()
if(NOT EXISTS "${DOS_LINKS}/grx20.h")
    message(WARNING "GRX20.H was not found in ${DJGPP_INCLUDE}")
endif()

# Do the same for #include lines in the project whose case differs from the
# file on disk, using the exact spelling in the #include.
set(CASE_LINKS "${CMAKE_BINARY_DIR}/case-links")
file(REMOVE_RECURSE "${CASE_LINKS}")
file(MAKE_DIRECTORY "${CASE_LINKS}")
foreach(f IN LISTS SOURCES HEADERS)
    file(STRINGS "${f}" lines REGEX "^[ \t]*#[ \t]*include[ \t]*[<\"]")
    foreach(line IN LISTS lines)
        if(NOT line MATCHES "include[ \t]*[<\"]([^>\"]+)[>\"]")
            continue()
        endif()
        set(inc "${CMAKE_MATCH_1}")
        if(inc MATCHES "\\\\")
            message(WARNING "${f}: use / instead of \\ in #include \"${inc}\" (DJGPP accepts it too)")
            continue()
        endif()
        if(EXISTS "${SRC_DIR}/${inc}" OR EXISTS "${HDR_DIR}/${inc}"
                OR EXISTS "${DOS_LINKS}/${inc}" OR EXISTS "${CASE_LINKS}/${inc}")
            continue()
        endif()
        string(TOLOWER "${inc}" want)
        set(found "")
        foreach(h IN LISTS HEADERS)
            file(RELATIVE_PATH a "${SRC_DIR}" "${h}")
            file(RELATIVE_PATH b "${HDR_DIR}" "${h}")
            string(TOLOWER "${a}" a)
            string(TOLOWER "${b}" b)
            if(want STREQUAL a OR want STREQUAL b)
                set(found "${h}")
                break()
            endif()
        endforeach()
        if(NOT found AND EXISTS "${DOS_LINKS}/${want}")
            set(found "${DOS_LINKS}/${want}")
        endif()
        if(found)
            get_filename_component(dir "${CASE_LINKS}/${inc}" DIRECTORY)
            file(MAKE_DIRECTORY "${dir}")
            file(CREATE_LINK "${found}" "${CASE_LINKS}/${inc}" SYMBOLIC)
        endif()
    endforeach()
endforeach()

add_library(elflord OBJECT ${SOURCES} ${HEADERS})
target_include_directories(elflord PRIVATE "${SRC_DIR}" "${HDR_DIR}" "${CASE_LINKS}")
target_compile_options(elflord PRIVATE -Wall -Wextra)

if(USE_CROSS)
    # The cross-compiler has its own C library headers. Use the DOS copy only
    # for what it lacks, such as GRX.
    target_compile_options(elflord PRIVATE -march=i486 "SHELL:-idirafter \"${DOS_LINKS}\"")
else()
    # Make the normal gcc look like DJGPP and read only DJGPP's headers.
    target_compile_options(elflord PRIVATE
        -m32 -nostdinc "SHELL:-isystem \"${DOS_LINKS}\""
        -U__linux__ -U__linux -Ulinux)
    target_compile_definitions(elflord PRIVATE
        __DJGPP__=2 __DJGPP_MINOR__=5 __GO32__ __MSDOS__ MSDOS)
endif()
