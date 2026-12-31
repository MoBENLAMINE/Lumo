cmake_minimum_required(VERSION 3.21)
project(nilo VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Widgets Quick QuickControls2 Network Multimedia DBus ShaderTools)
if(WIN32)
    # Windows' notification database is SQLite
    find_package(Qt6 REQUIRED COMPONENTS Sql)
endif()

# sherpa-onnx (offline speech recognition): the C API, onnxruntime included.
# Linux: fetched by scripts/fetch-sherpa.sh. Windows: downloaded here, checked
# against a pinned SHA-256 like the script does (bumping the version means
# updating both).
if(WIN32)
    set(SHERPA_NAME sherpa-onnx-v1.13.8-win-x64-shared-MD-Release)
    set(SHERPA_SHA256 3e971a04b2e0ba4dfa53d381a006367ce8c9f5f09b4ae00043e9845c2baded22)
    set(SHERPA_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/${SHERPA_NAME})
    if(NOT EXISTS ${SHERPA_DIR}/lib/sherpa-onnx-c-api.lib)
        set(archive ${CMAKE_CURRENT_SOURCE_DIR}/third_party/${SHERPA_NAME}.tar.bz2)
        file(DOWNLOAD https://github.com/k2-fsa/sherpa-onnx/releases/download/v1.13.8/${SHERPA_NAME}.tar.bz2 ${archive}
             EXPECTED_HASH SHA256=${SHERPA_SHA256} STATUS status)
        list(GET status 0 code)
        if(NOT code EQUAL 0)
            file(REMOVE ${archive})
            message(FATAL_ERROR "Couldn't fetch sherpa-onnx: ${status}")
        endif()
        file(ARCHIVE_EXTRACT INPUT ${archive} DESTINATION ${CMAKE_CURRENT_SOURCE_DIR}/third_party)
        file(REMOVE ${archive})
    endif()
    add_library(sherpa SHARED IMPORTED)
    set_target_properties(sherpa PROPERTIES
        IMPORTED_LOCATION ${SHERPA_DIR}/lib/sherpa-onnx-c-api.dll
        IMPORTED_IMPLIB ${SHERPA_DIR}/lib/sherpa-onnx-c-api.lib
        INTERFACE_INCLUDE_DIRECTORIES ${SHERPA_DIR}/include)
    set(SHERPA_RUNTIME ${SHERPA_DIR}/lib/sherpa-onnx-c-api.dll ${SHERPA_DIR}/lib/onnxruntime.dll
        ${SHERPA_DIR}/lib/onnxruntime_providers_shared.dll)
else()
    set(SHERPA_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/sherpa-onnx-v1.13.8-linux-x64-shared)
    if(NOT EXISTS ${SHERPA_DIR}/lib/libsherpa-onnx-c-api.so)
        execute_process(COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/scripts/fetch-sherpa.sh RESULT_VARIABLE fetched)
        if(NOT fetched EQUAL 0)
            message(FATAL_ERROR "Couldn't fetch sherpa-onnx; run scripts/fetch-sherpa.sh")
        endif()
    endif()
    add_library(sherpa SHARED IMPORTED)
    set_target_properties(sherpa PROPERTIES
        IMPORTED_LOCATION ${SHERPA_DIR}/lib/libsherpa-onnx-c-api.so
        INTERFACE_INCLUDE_DIRECTORIES ${SHERPA_DIR}/include)
endif()

if(WIN32)
    # Windows has no layer shell and no KDE: the island is an always-on-top
    # window, the shortcuts are RegisterHotKey (see src/Shell.cpp).
    add_compile_definitions(NOMINMAX UNICODE _UNICODE _WIN32_WINNT=0x0A00 WINVER=0x0A00)
else()
    find_package(LayerShellQt REQUIRED)
    find_package(KF6GlobalAccel REQUIRED)
    # KWin's blur behind the glass theme; without it, glass is only see-through.
    find_package(KF6WindowSystem QUIET)
endif()

qt_standard_project_setup(REQUIRES 6.5)
include(GNUInstallDirs)

option(NILO_BUILD_TESTS "Build the tests (needs Qt6 Test)" ON)

# The relay Claude Code runs on every hook: plain C, starts in about a millisecond.
# hook/protocol.h holds what it and the app must agree on.
add_executable(nilo-hook hook/nilo-hook.c hook/protocol.h)
if(MSVC)
    target_compile_options(nilo-hook PRIVATE /O2 /W3)
    target_compile_definitions(nilo-hook PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
    target_compile_options(nilo-hook PRIVATE -O2 -Wall -Wextra)
endif()
if(WIN32)
    target_link_libraries(nilo-hook PRIVATE advapi32)
endif()

# Left Ctrl alone: /dev/input on Linux, a low-level keyboard hook on Windows.
if(WIN32)
    set(NILO_EVDEV src/EvdevKeyWin.cpp)
else()
    set(NILO_EVDEV src/EvdevKey.cpp)
endif()
qt_add_executable(nilo
    src/main.cpp
    src/AgentHub.cpp src/AgentHub.h
    src/ChatBackend.cpp src/ChatBackend.h
    src/Diff.cpp src/Diff.h
    src/HookInstaller.cpp src/HookInstaller.h
    src/HookServer.cpp src/HookServer.h
    src/MapListModel.cpp src/MapListModel.h
    src/Shell.cpp src/Shell.h
    src/Packaged.cpp src/Packaged.h
    src/Sounds.cpp src/Sounds.h
    src/ActiveWindow.cpp src/ActiveWindow.h
    src/Dictation.cpp src/Dictation.h
    ${NILO_EVDEV} src/EvdevKey.h src/Keycodes.h
    src/Platform.cpp src/Platform.h
    src/Portal.cpp src/Portal.h
    src/Speech.cpp src/Speech.h
    src/Vocabulary.cpp src/Vocabulary.h
    src/PlanUsage.cpp src/PlanUsage.h
    src/CloudSessions.cpp src/CloudSessions.h
    src/Music.cpp src/MusicWin.cpp src/Music.h
    src/Beat.cpp src/Beat.h
    src/SystemStats.cpp src/SystemStats.h
    src/Controls.cpp src/ControlsWin.cpp src/Controls.h
    src/Power.cpp src/Power.h
    src/Tools.cpp src/Tools.h
    src/Weather.cpp src/Weather.h
    src/Notifications.cpp src/Notifications.h
    src/Prefs.cpp src/Prefs.h src/Vivid.h
    src/Looks.cpp src/Looks.h
    src/LookPreview.cpp src/LookPreview.h
    src/Lyrics.cpp src/Lyrics.h
    src/Calendar.cpp src/Calendar.h
    src/Companion.cpp src/Companion.h
    src/PhoneDesk.cpp src/PhoneDesk.h
    src/qrcodegen/qrcodegen.cpp src/qrcodegen/qrcodegen.hpp
    src/Backdrop.cpp src/Backdrop.h
    src/monocypher/monocypher.c src/monocypher/monocypher.h
    src/Risk.h
    src/Options.cpp src/Options.h
    src/Terminals.cpp src/Terminals.h
    src/Sessions.cpp src/Sessions.h
    src/Rules.cpp src/Rules.h
    src/Git.cpp src/Git.h
    src/Stats.cpp src/Stats.h
    src/UsageWatch.cpp src/UsageWatch.h
    src/RemoteAgents.cpp src/RemoteAgents.h
    src/Presence.cpp src/Presence.h
    src/Clipboard.cpp src/Clipboard.h
    src/Ocr.cpp src/Ocr.h
    src/Selection.cpp src/Selection.h
    src/Automations.cpp src/Automations.h
    src/Updates.cpp src/Updates.h
    src/Health.cpp src/Health.h
)
# src: the QML type registration includes Backdrop.h by its bare name
target_include_directories(nilo PRIVATE src hook)
if(WIN32)
    # DwmEnableBlurBehindWindow: the glass island's blur, limited to its shape (src/Shell.cpp).
    target_link_libraries(nilo PRIVATE dwmapi)
    # Launch at login for the Store build (src/StartupStore.cpp).
    target_sources(nilo PRIVATE src/StartupStore.cpp src/StartupStore.h)
    target_link_libraries(nilo PRIVATE WindowsApp)
endif()
# Finds sherpa's libraries next to the build, and in lib/nilo once installed.
set_target_properties(nilo PROPERTIES
    BUILD_RPATH ${SHERPA_DIR}/lib
    INSTALL_RPATH "$ORIGIN/../lib/nilo")

target_compile_definitions(nilo PRIVATE NILO_VERSION="${PROJECT_VERSION}")
if(KF6WindowSystem_FOUND)
    target_link_libraries(nilo PRIVATE KF6::WindowSystem)
    target_compile_definitions(nilo PRIVATE NILO_HAVE_KWINDOWSYSTEM)
endif()

# Translations (i18n/nilo_<language>.ts), built into the app when Qt's
# Linguist tools are installed; without them Nilo is in English only.
find_package(Qt6 QUIET COMPONENTS LinguistTools)
file(GLOB NILO_TS ${CMAKE_CURRENT_SOURCE_DIR}/i18n/nilo_*.ts)
if(Qt6LinguistTools_FOUND AND NILO_TS)
    qt_add_translations(nilo TS_FILES ${NILO_TS} RESOURCE_PREFIX "/i18n")
elseif(NILO_TS)
    message(WARNING "Qt Linguist tools not found: Nilo is built in English only (install qt6-tools).")
endif()
set(NILO_QML Island Mascot Ui Pulse SessionCard RequestCard ChatPane DiffView UsageRing PillButton SettingsWindow DictationBar MusicCard Outfit Wardrobe InstinctButton Icon IconButton Keycap
    Tip Toggle Tile Level Sparkline Timers MediaPage TodayPage ControlsPage SystemPage ToolsPage FullscreenPlayer Dashboard
    LiquidGlass Field Pick HoldButton NewSession ReviewWindow RecapCard CommandPalette Roamer Welcome
    SetGroup SetHeader SettingsNav SetTitle TitleBar SetRow AgentSettings IslandSettings HealthSettings
    IslandFrame PageNav Pattern ThemesPage ThemePreview LookThumb)
set(NILO_QML_FILES)
foreach(name IN LISTS NILO_QML)
    # Served from the module root so they all see the module's own qmldir (and the Ui singleton).
    set_source_files_properties(qml/${name}.qml PROPERTIES QT_RESOURCE_ALIAS ${name}.qml)
    list(APPEND NILO_QML_FILES qml/${name}.qml)
endforeach()
foreach(name IN ITEMS Themes Clothes)
    set_source_files_properties(qml/${name}.js PROPERTIES QT_RESOURCE_ALIAS ${name}.js)
    list(APPEND NILO_QML_FILES qml/${name}.js)
endforeach()
set_source_files_properties(qml/Ui.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(nilo
    URI Nilo
    VERSION 1.0
    QML_FILES ${NILO_QML_FILES}
)

# The liquid glass theme's shader (qml/LiquidGlass.qml), as qrc:/nilo/shaders/*.qsb
qt_add_shaders(nilo "nilo_shaders"
    PREFIX "/nilo"
    BASE qml
    FILES qml/shaders/liquidglass.frag
)

# The themes' fonts (src/Looks.cpp), all under the SIL Open Font License.
file(GLOB NILO_FONTS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} qml/fonts/*.ttf)
qt_add_resources(nilo "nilo_fonts"
    PREFIX "/nilo"
    BASE qml
    FILES ${NILO_FONTS} qml/fonts/OFL.txt
)

# What it takes to build the hook on another machine (src/RemoteAgents.cpp).
# Copies: a source file that is also a resource is no longer compiled.
set(NILO_REMOTE)
foreach(file IN ITEMS scripts/setup-remote.sh hook/nilo-hook.c hook/protocol.h)
    configure_file(${file} ${CMAKE_CURRENT_BINARY_DIR}/remote/${file} COPYONLY)
    list(APPEND NILO_REMOTE ${CMAKE_CURRENT_BINARY_DIR}/remote/${file})
endforeach()
qt_add_resources(nilo "nilo_remote"
    PREFIX "/nilo"
    BASE ${CMAKE_CURRENT_BINARY_DIR}
    FILES ${NILO_REMOTE}
)

target_link_libraries(nilo PRIVATE
    Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Quick Qt6::QuickControls2 Qt6::Network Qt6::Multimedia Qt6::DBus sherpa)
add_dependencies(nilo nilo-hook)

if(WIN32)
    # A GUI app: no console window behind the island.
    set_target_properties(nilo PROPERTIES WIN32_EXECUTABLE TRUE)
    # nilo.exe's icon (packaging/nilo.ico, rendered from the same SVG as the Linux one)
    # and its version, in the file's properties
    configure_file(packaging/nilo.rc.in ${CMAKE_CURRENT_BINARY_DIR}/nilo.rc @ONLY)
    target_sources(nilo PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/nilo.rc)
    target_link_libraries(nilo PRIVATE user32 advapi32 ole32 iphlpapi psapi powrprof setupapi
        windowsapp wlanapi wbemuuid dxva2 version dwmapi)
    target_compile_options(nilo PRIVATE /bigobj)
    target_link_libraries(nilo PRIVATE Qt6::Sql)
    # sherpa's DLLs next to nilo.exe, so it starts from the build folder.
    add_custom_command(TARGET nilo POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SHERPA_RUNTIME} $<TARGET_FILE_DIR:nilo>)

    # `cmake --install` gives a folder (bin/) that runs on its own: nilo.exe,
    # nilo-hook.exe, sherpa and the Qt libraries windeployqt picks.
    install(TARGETS nilo nilo-hook RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(FILES ${SHERPA_RUNTIME} DESTINATION ${CMAKE_INSTALL_BINDIR})
    # Microsoft's C++ runtime, for a PC that has never had it
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION ${CMAKE_INSTALL_BINDIR})
    set(CMAKE_INSTALL_UCRT_LIBRARIES FALSE)
    include(InstallRequiredSystemLibraries)
    qt_generate_deploy_qml_app_script(TARGET nilo OUTPUT_SCRIPT deploy_script NO_UNSUPPORTED_PLATFORM_ERROR)
    install(SCRIPT ${deploy_script})
else()
    target_link_libraries(nilo PRIVATE LayerShellQt::Interface KF6::GlobalAccel)

    install(TARGETS nilo nilo-hook RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(FILES ${SHERPA_DIR}/lib/libsherpa-onnx-c-api.so ${SHERPA_DIR}/lib/libonnxruntime.so
            DESTINATION ${CMAKE_INSTALL_LIBDIR}/nilo)
    configure_file(packaging/io.github.mobenlamine.nilo.desktop.in io.github.mobenlamine.nilo.desktop @ONLY)
    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/io.github.mobenlamine.nilo.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)

    install(FILES packaging/io.github.mobenlamine.nilo.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
endif()

if(NILO_BUILD_TESTS)
    enable_testing()
    find_package(Qt6 REQUIRED COMPONENTS Test)

    # End-to-end tests: the real hook against the real server.
    qt_add_executable(test_hub tests/test_hub.cpp
        src/AgentHub.cpp src/HookServer.cpp src/MapListModel.cpp src/Diff.cpp)
    target_include_directories(test_hub PRIVATE src hook)
    target_compile_definitions(test_hub PRIVATE NILO_HOOK_PATH="$<TARGET_FILE:nilo-hook>")
    target_link_libraries(test_hub PRIVATE Qt6::Core Qt6::Network Qt6::Test)
    add_dependencies(test_hub nilo-hook)
    add_test(NAME hub COMMAND test_hub)

    # settings.json merging, in a throwaway $HOME. Deploys the nilo-hook built next to it.
    qt_add_executable(test_installer tests/test_installer.cpp src/HookInstaller.cpp src/Diff.cpp src/Packaged.cpp)
    target_include_directories(test_installer PRIVATE src hook)
    target_link_libraries(test_installer PRIVATE Qt6::Core Qt6::Test)
    add_dependencies(test_installer nilo-hook)
    add_test(NAME installer COMMAND test_installer)

    # Cloud sessions: the list parser and how the hub shows them (no network).
    qt_add_executable(test_cloud tests/test_cloud.cpp src/CloudSessions.cpp src/AgentHub.cpp src/Diff.cpp src/MapListModel.cpp)
    target_include_directories(test_cloud PRIVATE src hook)
    target_link_libraries(test_cloud PRIVATE Qt6::Core Qt6::Network Qt6::Test)
    add_test(NAME cloud COMMAND test_cloud)

    # The calendar: iCal links and how events repeat.
    qt_add_executable(test_calendar tests/test_calendar.cpp src/Calendar.cpp)
    target_include_directories(test_calendar PRIVATE src)
    target_link_libraries(test_calendar PRIVATE Qt6::Core Qt6::Network Qt6::Test)
    add_test(NAME calendar COMMAND test_calendar)

    # Synced lyrics: the LRC reader and how song names are cleaned for the search.
    qt_add_executable(test_lyrics tests/test_lyrics.cpp src/Lyrics.cpp)
    target_include_directories(test_lyrics PRIVATE src)
    target_link_libraries(test_lyrics PRIVATE Qt6::Core Qt6::Network Qt6::Test)
    add_test(NAME lyrics COMMAND test_lyrics)

    # Notifications as pills: how dbus-monitor's output is read.
    qt_add_executable(test_notifications tests/test_notifications.cpp src/Notifications.cpp)
    target_include_directories(test_notifications PRIVATE src)
    target_link_libraries(test_notifications PRIVATE Qt6::Core Qt6::Test)
    if(WIN32)
        target_link_libraries(test_notifications PRIVATE Qt6::Sql)
    endif()
    add_test(NAME notifications COMMAND test_notifications)

    # The beat tracker, on synthetic songs.
    qt_add_executable(test_beat tests/test_beat.cpp src/Beat.cpp)
    target_include_directories(test_beat PRIVATE src)
    target_link_libraries(test_beat PRIVATE Qt6::Core Qt6::Test)
    if(WIN32)
        target_link_libraries(test_beat PRIVATE ole32)
    endif()
    add_test(NAME beat COMMAND test_beat)

    # The phone companion: signed requests, long polls and answers, over real sockets.
    qt_add_executable(test_companion tests/test_companion.cpp src/Companion.cpp src/qrcodegen/qrcodegen.cpp src/monocypher/monocypher.c
        src/AgentHub.cpp src/MapListModel.cpp src/Diff.cpp)
    target_include_directories(test_companion PRIVATE src hook)
    target_link_libraries(test_companion PRIVATE Qt6::Core Qt6::Network Qt6::Test)
    add_test(NAME companion COMMAND test_companion)

    # What Nilo does around the sessions: their files, git, limits, recap, rules, automations, other machines.
    qt_add_executable(test_agents tests/test_agents.cpp src/Options.cpp src/Terminals.cpp src/Sessions.cpp src/Rules.cpp src/Git.cpp
        src/Stats.cpp src/UsageWatch.cpp src/Automations.cpp src/RemoteAgents.cpp src/Updates.cpp src/Packaged.cpp src/ChatBackend.cpp src/ActiveWindow.cpp
        src/Platform.cpp src/HookServer.cpp src/AgentHub.cpp src/MapListModel.cpp src/Diff.cpp)
    target_include_directories(test_agents PRIVATE src hook)
    target_compile_definitions(test_agents PRIVATE NILO_HOOK_PATH="$<TARGET_FILE:nilo-hook>")
    target_link_libraries(test_agents PRIVATE Qt6::Core Qt6::Gui Qt6::Qml Qt6::Network Qt6::DBus Qt6::Test)
    if(WIN32)
        target_link_libraries(test_agents PRIVATE user32 dwmapi ole32 windowsapp psapi)
    endif()
    add_dependencies(test_agents nilo-hook)
    add_test(NAME agents COMMAND test_agents)

    # The themes: older settings, what is kept, and qml/Themes.js in a bare JavaScript engine.
    qt_add_executable(test_looks tests/test_looks.cpp src/Looks.cpp src/Prefs.cpp)
    target_include_directories(test_looks PRIVATE src)
    target_compile_definitions(test_looks PRIVATE NILO_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(test_looks PRIVATE Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::Test)
    if(WIN32)
        target_link_libraries(test_looks PRIVATE dwmapi advapi32)
    endif()
    add_test(NAME looks COMMAND test_looks)
    set_tests_properties(looks PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

    # Needs the Parakeet model (skipped otherwise).
    qt_add_executable(test_speech tests/test_speech.cpp src/Speech.cpp)
    target_include_directories(test_speech PRIVATE src)
    target_link_libraries(test_speech PRIVATE Qt6::Core Qt6::Network Qt6::Test sherpa)
    set_target_properties(test_speech PROPERTIES BUILD_RPATH ${SHERPA_DIR}/lib)
    if(WIN32)
        add_custom_command(TARGET test_speech POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SHERPA_RUNTIME} $<TARGET_FILE_DIR:test_speech>)
    endif()
    add_test(NAME speech COMMAND test_speech)

    qt_add_executable(test_vocabulary tests/test_vocabulary.cpp src/Vocabulary.cpp)
    target_include_directories(test_vocabulary PRIVATE src)
    target_link_libraries(test_vocabulary PRIVATE Qt6::Core Qt6::Test)
    add_test(NAME vocabulary COMMAND test_vocabulary)

    # Needs an MPRIS player named org.mpris.MediaPlayer2.nilotest (skipped otherwise).
    if(NOT WIN32)
        qt_add_executable(test_music tests/test_music.cpp src/Music.cpp)
        target_include_directories(test_music PRIVATE src)
        target_link_libraries(test_music PRIVATE Qt6::Core Qt6::Gui Qt6::Network Qt6::DBus Qt6::Test)
        add_test(NAME music COMMAND test_music)
    endif()
endif()
