find_package(Qt6 REQUIRED COMPONENTS Test)

qt_add_executable(tst_songbookcore tst_songbookcore.cpp)
target_link_libraries(tst_songbookcore PRIVATE songbookcore Qt6::Test)
add_test(NAME tst_songbookcore COMMAND tst_songbookcore)
target_compile_definitions(tst_songbookcore PRIVATE SONGBOOK_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
