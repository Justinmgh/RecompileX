cmake_minimum_required(VERSION 3.20)
project(RxProbe LANGUAGES CXX)

set(relinker "${CMAKE_CURRENT_SOURCE_DIR}/../../../core/relinker")
add_library(probe_image STATIC Probe.cpp Signature.cpp IpaArchive.cpp GamePackage.cpp LinkInputs.cpp "${relinker}/elfpatcher/src/macos/MacOsCodeSignature.cpp")
target_include_directories(probe_image PRIVATE "${relinker}/domain/include" "${relinker}/elfpatcher/include")
target_compile_features(probe_image PUBLIC cxx_std_20)
target_link_libraries(probe_image PUBLIC z)

if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
    enable_language(OBJCXX)
    add_library(RxReference SHARED Reference.cpp)
    set_target_properties(RxReference PROPERTIES
        FRAMEWORK TRUE
        MACOSX_FRAMEWORK_IDENTIFIER "com.recompilex.RxProbe.RxReference"
        MACOSX_FRAMEWORK_BUNDLE_NAME "RxReference"
        MACOSX_FRAMEWORK_BUNDLE_VERSION "1"
        MACOSX_FRAMEWORK_SHORT_VERSION_STRING "1.0"
        XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "com.recompilex.RxProbe.RxReference"
        XCODE_ATTRIBUTE_GCC_SYMBOLS_PRIVATE_EXTERN NO)
    add_executable(RxProbe MACOSX_BUNDLE Main.mm)
    add_dependencies(RxProbe RxReference)
    set_target_properties(RxProbe PROPERTIES
        MACOSX_BUNDLE_GUI_IDENTIFIER "$(PRODUCT_BUNDLE_IDENTIFIER)"
        MACOSX_BUNDLE_BUNDLE_NAME "RxProbe"
        MACOSX_BUNDLE_BUNDLE_VERSION "1"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "1.0"
        XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "com.recompilex.RxProbe"
        XCODE_ATTRIBUTE_GENERATE_INFOPLIST_FILE YES
        XCODE_ATTRIBUTE_INFOPLIST_KEY_UIApplicationSceneManifest_Generation YES
        XCODE_ATTRIBUTE_LD_RUNPATH_SEARCH_PATHS "@executable_path/Frameworks"
        XCODE_EMBED_FRAMEWORKS RxReference
        XCODE_EMBED_FRAMEWORKS_CODE_SIGN_ON_COPY YES
        XCODE_ATTRIBUTE_INFOPLIST_KEY_UILaunchScreen_Generation YES
        XCODE_ATTRIBUTE_CLANG_ENABLE_OBJC_ARC YES
        OBJCXX_STANDARD 20)
    target_link_libraries(RxProbe PRIVATE probe_image "-framework UIKit" "-framework Foundation" "-framework UniformTypeIdentifiers" "-framework CoreGraphics")
else()
    add_executable(probe_host Host.cpp)
    target_link_libraries(probe_host PRIVATE probe_image)
    include(CTest)
    if(BUILD_TESTING)
        find_package(Python3 REQUIRED COMPONENTS Interpreter)
        add_test(NAME probe_signature COMMAND Python3::Interpreter
            "${CMAKE_CURRENT_SOURCE_DIR}/test_probe.py" $<TARGET_FILE:probe_host>)
        add_executable(ipa_archive_tests IpaArchiveTests.cpp)
        target_link_libraries(ipa_archive_tests PRIVATE probe_image)
        add_test(NAME ipa_archive COMMAND ipa_archive_tests)
        add_executable(ipa_archive_host IpaArchiveHost.cpp)
        target_link_libraries(ipa_archive_host PRIVATE probe_image)
        add_test(NAME ipa_archive_malformed COMMAND Python3::Interpreter
            "${CMAKE_CURRENT_SOURCE_DIR}/test_ipa_archive.py" $<TARGET_FILE:ipa_archive_host>)
        add_executable(game_package_host GamePackageHost.cpp)
        target_link_libraries(game_package_host PRIVATE probe_image)
        add_test(NAME game_package COMMAND Python3::Interpreter
            "${CMAKE_CURRENT_SOURCE_DIR}/test_game_package.py" $<TARGET_FILE:game_package_host>)
        add_executable(link_inputs_host LinkInputsHost.cpp)
        target_link_libraries(link_inputs_host PRIVATE probe_image)
        add_test(NAME link_inputs COMMAND Python3::Interpreter
            "${CMAKE_CURRENT_SOURCE_DIR}/test_link_inputs.py" $<TARGET_FILE:link_inputs_host>)
    endif()
endif()
