juce_add_plugin(LucidDreamChorus
    VERSION 0.1.0
    COMPANY_NAME "Melancholy Dolphin"
    BUNDLE_ID com.melancholydolphin.luciddreamchorus
    PLUGIN_MANUFACTURER_CODE Mdph
    PLUGIN_CODE LdCh
    PRODUCT_NAME "Lucid Dream Chorus"
    FORMATS VST3
    VST3_CATEGORIES Fx Modulation
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(LucidDreamChorus PRIVATE Source/Processor.cpp Source/Editor.cpp)
target_compile_features(LucidDreamChorus PRIVATE cxx_std_20)
target_compile_definitions(LucidDreamChorus PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(LucidDreamChorus PRIVATE juce::juce_audio_processors juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags)

option(LDC_BUILD_TESTS "Build offline VST3 host for Lucid Dream Chorus" OFF)
if(LDC_BUILD_TESTS)
    add_executable(LucidDreamPreview Tests/Preview.cpp)
    target_compile_features(LucidDreamPreview PRIVATE cxx_std_20)
    target_link_libraries(LucidDreamPreview PRIVATE LucidDreamChorus)
    target_include_directories(LucidDreamPreview PRIVATE $<TARGET_PROPERTY:LucidDreamChorus,INCLUDE_DIRECTORIES>)
    target_compile_definitions(LucidDreamPreview PRIVATE $<TARGET_PROPERTY:LucidDreamChorus,COMPILE_DEFINITIONS>)
    juce_add_console_app(LucidDreamChecks VERSION 0.1.0 PRODUCT_NAME "LucidDreamChecks")
    target_sources(LucidDreamChecks PRIVATE Tests/Host.cpp)
    target_compile_features(LucidDreamChecks PRIVATE cxx_std_20)
    target_compile_definitions(LucidDreamChecks PRIVATE JUCE_PLUGINHOST_VST3=1
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
    target_link_libraries(LucidDreamChecks PRIVATE juce::juce_audio_processors juce::juce_audio_formats
        juce::juce_recommended_config_flags)
endif()
if(MSVC)
    target_compile_options(LucidDreamChorus PRIVATE /MP8 /utf-8)
    if(TARGET LucidDreamChecks)
        target_compile_options(LucidDreamChecks PRIVATE /MP8 /utf-8)
    endif()
endif()
