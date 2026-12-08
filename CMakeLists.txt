cmake_minimum_required(VERSION 3.22)

project(OpenGuitar VERSION 0.0.1 LANGUAGES C CXX)

add_subdirectory(libs/JUCE)

juce_add_console_app(OpenGuitar
    PRODUCT_NAME "Open Guitar"
    VERSION 0.0.1
)

target_sources(OpenGuitar
    PRIVATE
        src/Main.cpp
)

target_compile_features(OpenGuitar PRIVATE cxx_std_20)

target_link_libraries(OpenGuitar
    PRIVATE
        juce::juce_audio_devices
)