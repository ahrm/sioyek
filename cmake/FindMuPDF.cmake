# Upstream installs headers and libraries without a pkg-config file. Some
# distributions provide one with additional dependencies for static linking.
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
  pkg_check_modules(PC_MUPDF QUIET mupdf)
endif()

find_path(MuPDF_INCLUDE_DIR mupdf/fitz.h HINTS ${PC_MUPDF_INCLUDE_DIRS})
find_library(MuPDF_LIBRARY NAMES mupdf libmupdf HINTS ${PC_MUPDF_LIBRARY_DIRS})

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(MuPDF REQUIRED_VARS MuPDF_LIBRARY MuPDF_INCLUDE_DIR)

if(MuPDF_FOUND AND NOT TARGET MuPDF::MuPDF)
  add_library(MuPDF::MuPDF UNKNOWN IMPORTED)
  set_target_properties(MuPDF::MuPDF PROPERTIES
    IMPORTED_LOCATION "${MuPDF_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${MuPDF_INCLUDE_DIR}")

  if(MuPDF_LIBRARY MATCHES "\\.a$")
    if(PC_MUPDF_FOUND)
      set(_mupdf_deps ${PC_MUPDF_STATIC_LIBRARIES})
      list(REMOVE_ITEM _mupdf_deps mupdf)
      target_link_directories(MuPDF::MuPDF INTERFACE ${PC_MUPDF_STATIC_LIBRARY_DIRS})
      target_link_libraries(MuPDF::MuPDF INTERFACE ${_mupdf_deps})
      target_link_options(MuPDF::MuPDF INTERFACE ${PC_MUPDF_STATIC_LDFLAGS_OTHER})
    else()
      get_filename_component(_mupdf_libdir "${MuPDF_LIBRARY}" DIRECTORY)
      find_library(MuPDF_THIRD_LIBRARY mupdf-third HINTS "${_mupdf_libdir}" NO_DEFAULT_PATH)
      if(MuPDF_THIRD_LIBRARY)
        target_link_libraries(MuPDF::MuPDF INTERFACE "${MuPDF_THIRD_LIBRARY}")
      endif()
      # Static Linux builds can use system HarfBuzz even with libmupdf-third.
      if(UNIX AND NOT APPLE)
        find_library(MuPDF_HARFBUZZ_LIBRARY harfbuzz)
        if(MuPDF_HARFBUZZ_LIBRARY)
          target_link_libraries(MuPDF::MuPDF INTERFACE "${MuPDF_HARFBUZZ_LIBRARY}")
        endif()
      endif()
    endif()
  endif()
endif()
mark_as_advanced(MuPDF_INCLUDE_DIR MuPDF_LIBRARY MuPDF_THIRD_LIBRARY MuPDF_HARFBUZZ_LIBRARY)
