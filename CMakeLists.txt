cmake_minimum_required(VERSION 3.25)
project(WordPlay VERSION 1.0.0 DESCRIPTION "Practice your Spanish vocabulary with cards")

include(VelyraBuildUtils/VelyraBuildUtils.cmake)

if (CMAKE_BUILD_TYPE STREQUAL "Release")
    add_compile_definitions(SPDLOG_ACTIVE_LEVEL=SPDLOG_LEVEL_INFO)
endif ()

# https instead of ssh, so CI (which has no ssh key) can fetch it too
vl_find_or_fetch(VelyraAppFramework https://github.com/VelyraEngine/VelyraAppFramework.git v0.5.1)

# The words, chapters and the game, without any UI, so they can be tested
set(WORD_PLAY_HEADERS
    include/WordPlay/WordPlayInclude.hpp
    include/WordPlay/WordFile.hpp
    include/WordPlay/Library.hpp
    include/WordPlay/LibraryStorage.hpp
    include/WordPlay/Session.hpp
)

set(WORD_PLAY_SRC
    src/WordPlay/WordFile.cpp
    src/WordPlay/Library.cpp
    src/WordPlay/LibraryStorage.cpp
    src/WordPlay/Session.cpp
)

add_library(WordPlay STATIC ${WORD_PLAY_SRC} ${WORD_PLAY_HEADERS})
vl_configure_target(WordPlay)
target_link_libraries(WordPlay PUBLIC VelyraUtils)
target_include_directories(WordPlay PUBLIC include)

set(WORD_PLAY_APP_HEADERS
    src/WordPlayApp/WordPlayLayer.hpp
    src/WordPlayApp/WordPlayLayout.hpp
    src/WordPlayApp/Store.hpp
    src/WordPlayApp/Persistence.hpp
    src/WordPlayApp/Theme.hpp
    src/WordPlayApp/Ui.hpp

    src/WordPlayApp/Popups/ConfirmPopup.hpp
    src/WordPlayApp/Popups/StatsPopup.hpp
)

set(WORD_PLAY_APP_SRC
    src/WordPlayApp/WordPlayLayer.cpp
    src/WordPlayApp/WordPlayLayout.cpp
    src/WordPlayApp/Persistence.cpp
    src/WordPlayApp/Ui.cpp

    src/WordPlayApp/Popups/ConfirmPopup.cpp
    src/WordPlayApp/Popups/StatsPopup.cpp
)

add_executable(WordPlayApp main.cpp ${WORD_PLAY_APP_SRC} ${WORD_PLAY_APP_HEADERS})
vl_configure_target(WordPlayApp)
# The command keeps its old name, so `WordPlay` still starts the app
set_target_properties(WordPlayApp PROPERTIES OUTPUT_NAME WordPlay)
target_link_libraries(WordPlayApp PRIVATE WordPlay VelyraAppFramework)
target_include_directories(WordPlayApp PRIVATE src)
# ImGui and the framework are included almost everywhere, parse them once
target_precompile_headers(WordPlayApp PRIVATE
    <VelyraCore/ImGui/ImGui.hpp>
    <VelyraAppFramework/AppData.hpp>
    <WordPlay/Session.hpp>
)
# Installs the app and describes its .deb, see VelyraBuildUtils/cmake/Packaging.cmake
vl_package_app(TARGETS WordPlayApp GUI DISPLAY_NAME "WordPlay" CATEGORIES Education Languages)

set(WORD_PLAY_TEST_SRC
    test/TestWordFile.cpp
    test/TestLibrary.cpp
    test/TestSession.cpp
    test/TestLibraryStorage.cpp
)

if (BUILD_TESTING)
    add_executable(TestWordPlay ${WORD_PLAY_TEST_SRC})
    # Fetches GTest and adds the test to CTest
    vl_configure_test_target(TestWordPlay)
    target_link_libraries(TestWordPlay PRIVATE WordPlay)
endif ()
