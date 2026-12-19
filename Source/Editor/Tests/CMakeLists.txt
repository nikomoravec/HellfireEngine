add_executable(HellfireEditorTests
    EditorEntity.cpp
)

target_include_directories(HellfireEditorTests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../Public
)

target_link_libraries(HellfireEditorTests PRIVATE
    Hellfire::Engine
    Catch2::Catch2WithMain
)

catch_discover_tests(HellfireEditorTests)
