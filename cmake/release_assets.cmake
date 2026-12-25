# Configure-time validation for the shared development and Release content.
include("${CMAKE_CURRENT_LIST_DIR}/runtime_assets.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/manifest_asset_kinds.cmake")

# A manifest edit must be reconciled with the reviewed list above. The accepted
# bank and definition are both required in the audible release.
set(content "${PROJECT_SOURCE_DIR}/game/content")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${content}/manifest.json")
file(READ "${content}/manifest.json" manifest)
set(expected manifest.json tuning.json presentation.json)
string(JSON group_count LENGTH "${manifest}" assets)
math(EXPR last_group "${group_count} - 1")
foreach(group RANGE 0 ${last_group})
    string(JSON kind GET "${manifest}" assets ${group} kind)
    string(JSON directory GET "${manifest}" assets ${group} directory)
    string(REGEX REPLACE "^\\./" "" directory "${directory}")
    colourwars_manifest_extensions(extensions "${kind}")
    if(kind STREQUAL "sound_bank")
        string(JSON optional GET "${manifest}" assets ${group} optional)
        if(NOT optional)
            message(FATAL_ERROR "Release packages require optional sound banks")
        endif()
    endif()
    string(JSON name_count LENGTH "${manifest}" assets ${group} names)
    math(EXPR last_name "${name_count} - 1")
    foreach(index RANGE 0 ${last_name})
        string(JSON name GET "${manifest}" assets ${group} names ${index})
        foreach(extension IN LISTS extensions)
            colourwars_manifest_resolve(file "${content}" "${directory}${name}" "${extension}")
            list(APPEND expected "${file}")
        endforeach()
    endforeach()
endforeach()
# Locales load before the manifest, as presentation.json does, so they are not
# manifest entries: the index names them (docs/localisation.md).
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${content}/locales/locales.json")
file(READ "${content}/locales/locales.json" locale_index)
list(APPEND expected locales/locales.json)
string(JSON locale_count LENGTH "${locale_index}" locales)
if(locale_count GREATER 0)
    math(EXPR last_locale "${locale_count} - 1")
    foreach(index RANGE 0 ${last_locale})
        string(JSON tag GET "${locale_index}" locales ${index} tag)
        list(APPEND expected "locales/${tag}.json")
    endforeach()
endif()
# Check present audio at configure time too. An optional missing-bank build is
# valid; release_package.cmake requires the bank when installing/packaging.
execute_process(COMMAND "${CMAKE_COMMAND}"
    "-DBANK_DIR=${content}/sounds"
    -P "${CMAKE_CURRENT_LIST_DIR}/check_wave_bank.cmake"
    RESULT_VARIABLE bank_check)
if(NOT bank_check EQUAL 0)
    message(FATAL_ERROR "Release audio validation failed")
endif()
execute_process(COMMAND "${CMAKE_COMMAND}"
    "-DMUSIC_DIR=${content}/music"
    -P "${CMAKE_CURRENT_LIST_DIR}/check_music_streams.cmake"
    RESULT_VARIABLE music_check)
if(NOT music_check EQUAL 0)
    message(FATAL_ERROR "Release music validation failed")
endif()
execute_process(COMMAND "${CMAKE_COMMAND}"
    "-DFONT_DIR=${content}/fonts"
    -P "${CMAKE_CURRENT_LIST_DIR}/check_sprite_fonts.cmake"
    RESULT_VARIABLE font_check)
if(NOT font_check EQUAL 0)
    message(FATAL_ERROR "Release font validation failed")
endif()
list(SORT expected)
set(actual "${COLOURWARS_RUNTIME_ASSETS}")
list(SORT actual)
if(NOT actual STREQUAL expected)
    message(FATAL_ERROR "Manifest and cmake/runtime_assets.cmake disagree. Review the runtime asset list.")
endif()
foreach(asset IN LISTS COLOURWARS_RUNTIME_ASSETS)
    if(asset IN_LIST COLOURWARS_OPTIONAL_RUNTIME_ASSETS AND NOT EXISTS "${content}/${asset}")
        continue()
    endif()
    if(NOT EXISTS "${content}/${asset}")
        message(FATAL_ERROR "Missing release asset: ${asset}")
    endif()
endforeach()
