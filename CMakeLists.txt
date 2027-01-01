cmake_minimum_required(VERSION 3.20)
project(GW2_TraderBox_Addon)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
    add_compile_options(/MP)
endif()

if(DEFINED ENV{GW2_INSTALL_PATH})
    set(GW2_INSTALL_PATH "$ENV{GW2_INSTALL_PATH}" CACHE PATH "Path to the Guild Wars 2 installation directory" FORCE)
else()
    set(GW2_INSTALL_PATH "D:/GW2" CACHE PATH "Path to the Guild Wars 2 installation directory")
endif()
set(GW2_SECOND_INSTALL_PATH "D:/GW2_2" CACHE PATH "Path to a second Guild Wars 2 installation directory, skipped if it has no addons directory")

include(FetchContent)
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.80
)
FetchContent_MakeAvailable(imgui)

file(GLOB IMGUI_SOURCES ${imgui_SOURCE_DIR}/*.cpp)
add_library(third_party_libs STATIC ${IMGUI_SOURCES})
target_include_directories(third_party_libs PUBLIC
    ${imgui_SOURCE_DIR}
    "."
)

if(NOT EXISTS "${CMAKE_SOURCE_DIR}/common/CMakeLists.txt")
    message(FATAL_ERROR "The submodules are missing, run: git submodule update --init")
endif()
add_subdirectory(common)

add_library(GW2_TraderBox SHARED
    "src/entry.cpp"
    "src/Accounts.cpp"
    "src/Conversions.cpp"
    "src/Data.cpp"
    "src/Notifications.cpp"
    "src/OrdersTab.cpp"
    "src/PricesTab.cpp"
    "src/Render.cpp"
    "src/RenderUI.cpp"
    "src/Settings.cpp"
    "src/TradeHistory.cpp"
    "src/TradingPin.cpp"
    "src/Trading.cpp"
)
target_include_directories(GW2_TraderBox PRIVATE "src" "resources")
target_link_libraries(GW2_TraderBox PRIVATE addon_common)
# The label next to the trading post needs a private library, without it the addon is built without the label.
set(GW2_RE_DIR "${CMAKE_SOURCE_DIR}/../GW2_SquadNotes/GW2_RE" CACHE PATH "Path to the GW2_RE repository")
if(EXISTS "${GW2_RE_DIR}/CMakeLists.txt")
    add_subdirectory("${GW2_RE_DIR}" "${CMAKE_BINARY_DIR}/GW2_RE")
    target_link_libraries(GW2_TraderBox PRIVATE gw2_re)
    target_compile_definitions(GW2_TraderBox PRIVATE HAS_TRADING_PIN)
endif()
set_target_properties(GW2_TraderBox PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_SOURCE_DIR}/bin/debug"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_SOURCE_DIR}/bin/release"
)

foreach(directory IN ITEMS "${GW2_INSTALL_PATH}/addons" "${GW2_SECOND_INSTALL_PATH}/addons")
    if(IS_DIRECTORY "${directory}")
        add_custom_command(TARGET GW2_TraderBox POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:GW2_TraderBox>" "${directory}"
            COMMENT "Copying GW2_TraderBox.dll to ${directory}"
        )
    endif()
endforeach()
