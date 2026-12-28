# Fertiges Spiel als Ordner und Archiv: cmake --install build --component Spiel, danach cpack (docs/paket.md).
#
#   Call of the Vogt/
#     Call of the Vogt(.exe)
#     game/        alles, was das Spiel liest
#     licenses/    Lizenz des Spiels, der Engine und aller Bibliotheken
#     LIESMICH.txt

if(TD_PAKET)
    if(WIN32)
        # Kein schwarzes Konsolenfenster hinter dem Spiel; Ausgaben gehen weiter in eine Umleitung.
        set_target_properties(fuh_tower_defense PROPERTIES WIN32_EXECUTABLE ON)
        if(MSVC)
            target_link_options(fuh_tower_defense PRIVATE /ENTRY:mainCRTStartup)
        endif()
    elseif(NOT APPLE)
        target_link_options(fuh_tower_defense PRIVATE -static-libstdc++ -static-libgcc)
    endif()
endif()

set(td_name "Call of the Vogt")
# Die Datei selbst bekommt den Namen des Spiels, das CMake-Ziel behält seinen.
install(PROGRAMS "$<TARGET_FILE:fuh_tower_defense>" DESTINATION . RENAME "${td_name}${CMAKE_EXECUTABLE_SUFFIX}" COMPONENT Spiel)
install(FILES project.json game.json audio.json balance.json DESTINATION game COMPONENT Spiel)
install(DIRECTORY levels prefabs effects assets DESTINATION game COMPONENT Spiel PATTERN "*.md" EXCLUDE)
install(FILES LICENSE CREDITS.md DESTINATION licenses COMPONENT Spiel)
install(DIRECTORY licenses/ DESTINATION licenses COMPONENT Spiel)
install(FILES "${FUHGAME_ENGINE_DIR}/LICENSE" "${FUHGAME_ENGINE_DIR}/THIRD_PARTY.md" DESTINATION licenses/FuhGameEngine COMPONENT Spiel)
install(DIRECTORY "${FUHGAME_ENGINE_DIR}/licenses/" DESTINATION licenses/FuhGameEngine COMPONENT Spiel)
install(FILES "${FUHGAME_ENGINE_DIR}/third_party/miniaudio/LICENSE.miniaudio.txt" "${FUHGAME_ENGINE_DIR}/third_party/stb/LICENSE.stb_vorbis.txt"
        DESTINATION licenses/FuhGameEngine COMPONENT Spiel)
install(FILES cmake/LIESMICH.txt DESTINATION . COMPONENT Spiel)

set(CPACK_PACKAGE_NAME "Call-of-the-Vogt")
set(CPACK_PACKAGE_VENDOR "FuhMhanShu")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "${td_name}")
set(CPACK_COMPONENTS_ALL Spiel) # nichts von den Bibliotheken
set(CPACK_COMPONENTS_GROUPING ALL_COMPONENTS_IN_ONE)
set(CPACK_ARCHIVE_COMPONENT_INSTALL ON)
set(CPACK_COMPONENT_INCLUDE_TOPLEVEL_DIRECTORY ON) # beim Auspacken entsteht ein Ordner, kein Haufen Dateien
set(CPACK_THREADS 0)
if(WIN32)
    set(CPACK_GENERATOR ZIP)
    find_program(td_nsis NAMES makensis PATHS "$ENV{ProgramFiles\(x86\)}/NSIS" "$ENV{ProgramFiles}/NSIS")
    if(td_nsis)
        list(APPEND CPACK_GENERATOR NSIS)
    endif()
    set(CPACK_NSIS_DISPLAY_NAME "${td_name}")
    set(CPACK_NSIS_PACKAGE_NAME "${td_name}")
    set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
    set(CPACK_NSIS_CREATE_ICONS_EXTRA "CreateShortCut '$SMPROGRAMS\\\\$STARTMENU_FOLDER\\\\${td_name}.lnk' '$INSTDIR\\\\${td_name}.exe'")
    set(CPACK_NSIS_DELETE_ICONS_EXTRA "Delete '$SMPROGRAMS\\\\$START_MENU\\\\${td_name}.lnk'")
    set(CPACK_PACKAGE_FILE_NAME "Call-of-the-Vogt-${PROJECT_VERSION}-windows-x64")
else()
    set(CPACK_GENERATOR TGZ)
    set(CPACK_PACKAGE_FILE_NAME "Call-of-the-Vogt-${PROJECT_VERSION}-linux-${CMAKE_SYSTEM_PROCESSOR}")
endif()
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_BINARY_DIR}/LICENSE.txt")
file(READ LICENSE td_license)
string(ASCII 239 187 191 td_bom) # ohne diese Marke zeigt das Installationsprogramm falsche Umlaute
file(WRITE "${CPACK_RESOURCE_FILE_LICENSE}" "${td_bom}${td_license}")
include(CPack)
