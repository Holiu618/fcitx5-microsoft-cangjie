add_library(microsoft_cangjie_core STATIC
    cangjie_table.cpp
    table_locator.cpp
    wildcard.cpp
    sound.cpp
)
target_include_directories(microsoft_cangjie_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(microsoft_cangjie_core PRIVATE PkgConfig::CANBERRA)
target_compile_features(microsoft_cangjie_core PUBLIC cxx_std_20)
set_target_properties(microsoft_cangjie_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
