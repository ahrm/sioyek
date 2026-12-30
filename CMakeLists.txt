cmake_minimum_required(VERSION 3.16)
project(sioyek VERSION 2.0.0 LANGUAGES C CXX)

include(GNUInstallDirs)
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

option(SIOYEK_USE_SYSTEM_SQLITE "Use installed SQLite" OFF)
option(SIOYEK_USE_SYSTEM_MUPDF "Use installed MuPDF" OFF)
option(SIOYEK_USE_SYSTEM_ZLIB "Use installed zlib" OFF)
option(SIOYEK_USE_SYSTEM_SYNCTEX "Use installed SyncTeX" OFF)
option(SIOYEK_USE_SYSTEM_RAPIDFUZZ "Use installed RapidFuzz C++" OFF)
option(SIOYEK_USE_SYSTEM_UTFCPP "Use installed UTF8-CPP" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Qt Stuff
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core)
if(QT_VERSION_MAJOR GREATER_EQUAL 6)
  find_package(Qt6 REQUIRED COMPONENTS
        Core Gui Widgets Network OpenGL QuickWidgets
        Svg TextToSpeech OpenGLWidgets
  )
else()
  find_package(Qt5 REQUIRED COMPONENTS
        Core Gui Widgets Network OpenGL QuickWidgets
        Svg TextToSpeech OpenGLExtensions
  )
endif()

if(APPLE AND TARGET WrapOpenGL::WrapOpenGL)
  set_property(TARGET WrapOpenGL::WrapOpenGL PROPERTY INTERFACE_LINK_LIBRARIES "-framework OpenGL")
endif()

qt_standard_project_setup()

qt_add_executable(sioyek WIN32 MACOSX_BUNDLE
    resources.qrc
    pdf_viewer/OpenWithApplication.cpp pdf_viewer/OpenWithApplication.h
    pdf_viewer/RunGuard.cpp pdf_viewer/RunGuard.h
    pdf_viewer/book.cpp pdf_viewer/book.h
    pdf_viewer/checksum.cpp pdf_viewer/checksum.h
    pdf_viewer/config.cpp pdf_viewer/config.h
    pdf_viewer/coordinates.cpp pdf_viewer/coordinates.h
    pdf_viewer/database.cpp pdf_viewer/database.h
    pdf_viewer/document.cpp pdf_viewer/document.h
    pdf_viewer/document_view.cpp pdf_viewer/document_view.h
    pdf_viewer/fts_fuzzy_match.h
    pdf_viewer/input.cpp pdf_viewer/input.h
    pdf_viewer/main.cpp
    pdf_viewer/main_widget.cpp pdf_viewer/main_widget.h
    pdf_viewer/mysortfilterproxymodel.cpp pdf_viewer/mysortfilterproxymodel.h
    pdf_viewer/new_file_checker.cpp pdf_viewer/new_file_checker.h
    pdf_viewer/path.cpp pdf_viewer/path.h
    pdf_viewer/pdf_renderer.cpp pdf_viewer/pdf_renderer.h
    pdf_viewer/pdf_view_opengl_widget.cpp pdf_viewer/pdf_view_opengl_widget.h
    pdf_viewer/touchui/TouchAudioButtons.cpp pdf_viewer/touchui/TouchAudioButtons.h
    pdf_viewer/touchui/TouchCheckbox.cpp pdf_viewer/touchui/TouchCheckbox.h
    pdf_viewer/touchui/TouchConfigMenu.cpp pdf_viewer/touchui/TouchConfigMenu.h
    pdf_viewer/touchui/TouchCopyOptions.cpp pdf_viewer/touchui/TouchCopyOptions.h
    pdf_viewer/touchui/TouchDeleteButton.cpp pdf_viewer/touchui/TouchDeleteButton.h
    pdf_viewer/touchui/TouchDrawControls.cpp pdf_viewer/touchui/TouchDrawControls.h
    pdf_viewer/touchui/TouchGenericButtons.cpp pdf_viewer/touchui/TouchGenericButtons.h
    pdf_viewer/touchui/TouchHighlightButtons.cpp pdf_viewer/touchui/TouchHighlightButtons.h
    pdf_viewer/touchui/TouchListView.cpp pdf_viewer/touchui/TouchListView.h
    pdf_viewer/touchui/TouchMacroEditor.cpp pdf_viewer/touchui/TouchMacroEditor.h
    pdf_viewer/touchui/TouchMainMenu.cpp pdf_viewer/touchui/TouchMainMenu.h
    pdf_viewer/touchui/TouchMarkSelector.cpp pdf_viewer/touchui/TouchMarkSelector.h
    pdf_viewer/touchui/TouchPageSelector.cpp pdf_viewer/touchui/TouchPageSelector.h
    pdf_viewer/touchui/TouchRangeSelectUI.cpp pdf_viewer/touchui/TouchRangeSelectUI.h
    pdf_viewer/touchui/TouchRectangleSelectUI.cpp pdf_viewer/touchui/TouchRectangleSelectUI.h
    pdf_viewer/touchui/TouchSearchButtons.cpp pdf_viewer/touchui/TouchSearchButtons.h
    pdf_viewer/touchui/TouchSettings.cpp pdf_viewer/touchui/TouchSettings.h
    pdf_viewer/touchui/TouchSlider.cpp pdf_viewer/touchui/TouchSlider.h
    pdf_viewer/touchui/TouchTextEdit.cpp pdf_viewer/touchui/TouchTextEdit.h
    pdf_viewer/ui.cpp pdf_viewer/ui.h
    pdf_viewer/utils.cpp pdf_viewer/utils.h
)

if(APPLE)
    file(GLOB_RECURSE SIOYEK_SHADER_FILES CONFIGURE_DEPENDS
      "${CMAKE_CURRENT_SOURCE_DIR}/pdf_viewer/shaders/*"
    )

    target_sources(sioyek PRIVATE
      pdf_viewer/keys.config
      pdf_viewer/prefs.config
      ${SIOYEK_SHADER_FILES}
    )

    set_source_files_properties(
      pdf_viewer/keys.config
      pdf_viewer/prefs.config
        PROPERTIES MACOSX_PACKAGE_LOCATION "Resources"
    )

    set_source_files_properties(
      ${SIOYEK_SHADER_FILES}
        PROPERTIES MACOSX_PACKAGE_LOCATION "Resources/shaders"
    )

  target_sources(sioyek PRIVATE
        pdf_viewer/macos_specific.mm
  )
endif()

target_compile_options(sioyek PRIVATE -Wno-inconsistent-missing-override)

target_include_directories(sioyek PRIVATE pdf_viewer)

target_compile_definitions(sioyek PRIVATE
    QT_OPENGLEXTENSIONS_LIB
    QT_OPENGL_LIB
    QT_WIDGETS_LIB
)

target_link_libraries(sioyek PRIVATE
    Qt::Core
    Qt::Gui
    Qt::Network
    Qt::OpenGL
    Qt::QuickWidgets
    Qt::Svg
    Qt::TextToSpeech
    Qt::Widgets
)

if(ANDROID)
  target_compile_definitions(sioyek PRIVATE SIOYEK_ANDROID)
elseif(SIOYEK_USE_SYSTEM_SYNCTEX)
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(SYNCTEX REQUIRED IMPORTED_TARGET synctex)
  target_link_libraries(sioyek PRIVATE PkgConfig::SYNCTEX)
else()
  target_include_directories(sioyek PRIVATE pdf_viewer/synctex)
  target_sources(sioyek PRIVATE
    pdf_viewer/synctex/synctex_parser.c pdf_viewer/synctex/synctex_parser.h
    pdf_viewer/synctex/synctex_parser_utils.c pdf_viewer/synctex/synctex_parser_utils.h
  )
endif()

if(WIN32)
  target_compile_definitions(sioyek PRIVATE
        _CRT_SECURE_NO_WARNINGS
        _CRT_NONSTDC_NO_DEPRECATE
        NOMINMAX
  )

  if(MSVC)
    target_compile_options(sioyek PRIVATE /bigobj /MP)
  endif()
endif()

if(UNIX AND NOT APPLE)
  target_compile_definitions(sioyek PRIVATE
        LINUX_STANDARD_PATHS
  )
endif()

if(SIOYEK_USE_SYSTEM_SQLITE)
  find_package(SQLite3 REQUIRED)
  target_link_libraries(sioyek PRIVATE SQLite::SQLite3)
else()
  target_include_directories(sioyek PRIVATE third_party/sqlite)
  target_sources(sioyek PRIVATE third_party/sqlite/sqlite3.c)
endif()

if(SIOYEK_USE_SYSTEM_RAPIDFUZZ)
  find_package(rapidfuzz CONFIG REQUIRED)
  target_link_libraries(sioyek PRIVATE rapidfuzz::rapidfuzz)
else()
  target_include_directories(sioyek PRIVATE third_party/rapidfuzz/include)
endif()

if(SIOYEK_USE_SYSTEM_UTFCPP)
  find_package(utf8cpp CONFIG REQUIRED)
  target_link_libraries(sioyek PRIVATE utf8cpp::utf8cpp)
else()
  target_include_directories(sioyek PRIVATE third_party/utfcpp)
endif()

if(SIOYEK_USE_SYSTEM_MUPDF)
  find_package(MuPDF REQUIRED)
  target_link_libraries(sioyek PRIVATE MuPDF::MuPDF)
else()
  target_include_directories(sioyek PRIVATE mupdf/include)
  if(WIN32)
    set(mupdf_dir "${CMAKE_CURRENT_SOURCE_DIR}/mupdf/platform/win32/x64")
    target_link_libraries(sioyek PRIVATE
      debug "${mupdf_dir}/Debug/libmupdf.lib"
      optimized "${mupdf_dir}/Release/libmupdf.lib")
  else()
    set(mupdf_dir "${CMAKE_CURRENT_SOURCE_DIR}/mupdf/build/release")
    target_link_libraries(sioyek PRIVATE
      "${mupdf_dir}/libmupdf.a"
      "${mupdf_dir}/libmupdf-third.a"
      "${mupdf_dir}/libmupdf-threads.a")
    if(NOT APPLE)
      # Our Linux MuPDF build uses USE_SYSTEM_HARFBUZZ=yes.
      find_package(HarfBuzz REQUIRED)
      if(TARGET harfbuzz::harfbuzz)
        target_link_libraries(sioyek PRIVATE harfbuzz::harfbuzz)
      elseif(TARGET HarfBuzz::HarfBuzz)
        target_link_libraries(sioyek PRIVATE HarfBuzz::HarfBuzz)
      else()
        target_link_libraries(sioyek PRIVATE ${HARFBUZZ_LIBRARIES})
      endif()
    endif()
  endif()
endif()

if(SIOYEK_USE_SYSTEM_ZLIB)
  find_package(ZLIB REQUIRED)
  target_link_libraries(sioyek PRIVATE ZLIB::ZLIB)
else()
  set(ZLIB_BUILD_TESTING OFF)
  set(ZLIB_BUILD_SHARED OFF)
  set(ZLIB_INSTALL OFF)
  add_subdirectory(zlib EXCLUDE_FROM_ALL)
  target_link_libraries(sioyek PRIVATE ZLIB::ZLIBSTATIC)
endif()

if((QT_VERSION_MAJOR GREATER 5))
  target_compile_definitions(sioyek PRIVATE
        SIOYEK_QT6
  )

  target_link_libraries(sioyek PRIVATE
        Qt::OpenGLWidgets
  )
endif()

add_library(fzf STATIC
    fzf/fzf.c
    fzf/fzf.h
)

target_link_libraries(sioyek PRIVATE ${CMAKE_DL_LIBS} fzf)

if(APPLE)
  target_link_libraries(sioyek PRIVATE "-framework AppKit")
else()
  string(REPLACE "-mno-direct-extern-access" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
endif()

install(TARGETS sioyek
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(UNIX AND NOT APPLE AND NOT ANDROID)
  install(DIRECTORY pdf_viewer/shaders/
          DESTINATION ${CMAKE_INSTALL_DATADIR}/sioyek/shaders)
  install(FILES tutorial.pdf
          DESTINATION ${CMAKE_INSTALL_DATADIR}/sioyek)
  install(FILES pdf_viewer/keys.config pdf_viewer/prefs.config
          DESTINATION ${CMAKE_INSTALL_DATADIR}/sioyek)
  install(FILES resources/sioyek.desktop
          DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
  install(FILES resources/sioyek-icon-linux.png
          DESTINATION ${CMAKE_INSTALL_DATADIR}/pixmaps)
  install(FILES resources/sioyek.1
          DESTINATION ${CMAKE_INSTALL_MANDIR}/man1)
endif()

qt_generate_deploy_app_script(
    TARGET sioyek
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
