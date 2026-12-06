
if (MSVC)
    add_compile_options(
            /wd4201 # nameless struct/union
            /wd4100 # unreferenced formal parameter
            /wd4115 # named type definition in parentheses
    )
endif ()

# sigh...
include_directories(.)
include_directories(dlls)

###################################################################################
# External Libraries

add_subdirectory(dlls/JPEGLIB)
add_subdirectory(dlls/MPEGLIB)

add_subdirectory(extern/acm)
set_target_properties(acm PROPERTIES FOLDER "External")
set_target_properties(acm-tests PROPERTIES FOLDER "External")

add_subdirectory(extern/ode)

set(LZ4_BUILD_CLI OFF CACHE BOOL "")
add_subdirectory(extern/lz4/build/cmake)
set_target_properties(lz4_static PROPERTIES FOLDER "External")

add_subdirectory(extern/zlib)

###################################################################################
# Libraries

add_subdirectory(dlls/MAD_loadSave)
add_subdirectory(dlls/MAD_mem)
add_subdirectory(dlls/MAD_rasterize)

include_directories(libraries)
add_subdirectory(libraries)

###################################################################################
# Apps

if (JADED_BUILD_TOOLS)
    add_subdirectory(tools/unpacker)
endif ()

add_subdirectory(main)          # Main Program
