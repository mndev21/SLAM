#----------------------------------------------------------------
# Generated CMake target import file for configuration "RelWithDebInfo".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "pangolin_viewer::pangolin_viewer" for configuration "RelWithDebInfo"
set_property(TARGET pangolin_viewer::pangolin_viewer APPEND PROPERTY IMPORTED_CONFIGURATIONS RELWITHDEBINFO)
set_target_properties(pangolin_viewer::pangolin_viewer PROPERTIES
  IMPORTED_LOCATION_RELWITHDEBINFO "${_IMPORT_PREFIX}/lib/libpangolin_viewer.so"
  IMPORTED_SONAME_RELWITHDEBINFO "libpangolin_viewer.so"
  )

list(APPEND _IMPORT_CHECK_TARGETS pangolin_viewer::pangolin_viewer )
list(APPEND _IMPORT_CHECK_FILES_FOR_pangolin_viewer::pangolin_viewer "${_IMPORT_PREFIX}/lib/libpangolin_viewer.so" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)
