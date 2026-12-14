cmake_minimum_required(VERSION 3.22)

project(AudioPlugins LANGUAGES C CXX)

add_subdirectory(JUCE EXCLUDE_FROM_ALL)
add_subdirectory(effect_plugins/LucidDreamChorus)

# Register each plugin here after adding its own CMakeLists.txt.
# add_subdirectory(effect_plugins/MyEffect)
# add_subdirectory(generator_plugins/MyGenerator)
