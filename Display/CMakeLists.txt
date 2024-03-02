set(TARGET_NAME display)
add_library(${TARGET_NAME})

target_include_directories(${TARGET_NAME} PUBLIC
        "fonts"
        "hw"
        "wm"
        "wm/widget")


target_compile_features(${TARGET_NAME} PUBLIC cxx_std_17)
target_compile_definitions(${TARGET_NAME} PRIVATE SPDLOG_ACTIVE_LEVEL=0)

target_link_libraries(${TARGET_NAME} PUBLIC util bat iconv spdlog pthread)

target_sources(${TARGET_NAME} PRIVATE
        "XbmUI.cpp"
        "fonts/ASC16.cpp"
        "fonts/Fonts.cpp"
        "fonts/HZK16.cpp"
        "hw/FBDevice.cpp"
        "wm/EventHandler.cpp"
        "wm/Widget.cpp"
        "wm/Window.cpp"
        "wm/WindowManager.cpp"
        "wm/widget/IPEdit.cpp"
        "wm/widget/IPEditV3.cpp"
        "wm/widget/Label.cpp"
        "wm/widget/ListAutoScroll.cpp"
        "wm/widget/ListBox.cpp"
        "wm/widget/TextEditor.cpp"
        "wm/widget/TextEditV3.cpp"
        "wm/widget/DataGrid.cpp"
        "XbmUIV3.cpp"
        )