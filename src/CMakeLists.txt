add_library(ini_file INTERFACE)
add_library(ini_file::ini_file ALIAS ini_file)

target_include_directories(ini_file
    INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:>
)

install(DIRECTORY / DESTINATION src)