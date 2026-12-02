add_library(microsoftcangjie MODULE
    candidate_word.cpp
    engine.cpp
    fullwidth_punctuation.cpp
)
set_target_properties(microsoftcangjie PROPERTIES PREFIX "lib")
target_link_libraries(microsoftcangjie PRIVATE
    microsoft_cangjie_core
    Fcitx5::Core
    ${CANBERRA_LIBRARIES}
)
target_compile_definitions(microsoftcangjie PRIVATE
    FCITX5_MICROSOFT_CANGJIE_DATA_DIR="${MICROSOFT_CANGJIE_DATA_DIR}"
)
target_link_options(microsoftcangjie PRIVATE -Wl,--no-undefined)

install(TARGETS microsoftcangjie DESTINATION "${CMAKE_INSTALL_LIBDIR}/fcitx5")
