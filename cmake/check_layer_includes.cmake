# Holds game/ to the layering facts docs/architecture.md lists under
# "Dependency direction" (AGENTS.md, "Architecture"):
#
#   - nothing in objects/, ai/, carried/, config/, save/, input/ or match/
#     includes a states/ header;
#   - carried/ includes nothing in the game but the precompiled header and
#     its own headers;
#   - ai/ reaches objects/ only through the value headers and the
#     paintable_object.h interface named in AI_OBJECTS_ALLOWED below;
#   - objects/ headers include at most presentation_match.h from
#     config/presentation/, and ai/ sources and headers include none;
#   - objects/, ai/, carried/, config/, save/, input/ and match/ never name
#     GameData in code (comments and string literals may);
#   - outside game/debug/, the developer tools are reached only through the
#     three seam headers and dev_tools.h (and debug_director.h is disallowed
#     in objects/, ai/ and carried/);
#   - game/config/paint_fill_json.h stays engine-free (stdlib, rapidjson and
#     game/contracts/ only).
#
# Run with -DGAME_DIR=<repo>/game.
if(NOT DEFINED GAME_DIR)
    message(FATAL_ERROR "check_layer_includes: GAME_DIR is not set")
endif()
if(NOT IS_DIRECTORY "${GAME_DIR}/objects" OR NOT IS_DIRECTORY "${GAME_DIR}/ai"
   OR NOT IS_DIRECTORY "${GAME_DIR}/carried" OR NOT IS_DIRECTORY "${GAME_DIR}/debug")
    message(FATAL_ERROR "check_layer_includes: ${GAME_DIR} is not the game folder")
endif()

# The objects/ headers ai/ may include: values and the paintable interface,
# never Level, Player, Weapon or a gate (docs/architecture.md, BotWorld).
set(AI_OBJECTS_ALLOWED
    aim_facing.h
    paintable_object.h
    player_input_data.h
    player_team.h
    sub_type.h
    weapon_type.h
)
# The game/debug/ headers code outside game/debug/ may include.
set(DEBUG_SEAM
    debug_director.h
    debug_targets.h
    debug_overlay_draw.h
    dev_tools.h
)

set(offenders "")
set(include_regex "^[ \t]*#[ \t]*include[ \t]*[\"<]([^\">]+)[\">]")

function(report file rule line)
    file(RELATIVE_PATH shown "${GAME_DIR}/.." "${file}")
    string(STRIP "${line}" line)
    set(offenders "${offenders}\n    ${shown}: ${rule}\n      ${line}" PARENT_SCOPE)
endfunction()

include("${CMAKE_CURRENT_LIST_DIR}/cpp_comment_strip.cmake")

# The normalized, lowercased quoted or angle-bracket includes of one file
# (comments and multi-line raw strings ignored). Rejects macro-expanded #include lines.
function(file_includes file code out)
    get_filename_component(file_dir "${file}" DIRECTORY)
    get_filename_component(repo_root "${GAME_DIR}/.." ABSOLUTE)
    string(REPLACE "\r" "" clean "${code}")
    string(REPLACE ";" "\\;" clean "${clean}")
    string(REPLACE "\n" ";" lines "${clean}")
    set(result "")
    foreach(line IN LISTS lines)
        if(NOT line MATCHES "^[ \t]*#[ \t]*include")
            continue()
        endif()
        if(line MATCHES "${include_regex}")
            string(REPLACE "\\" "/" raw "${CMAKE_MATCH_1}")
            cmake_path(NORMAL_PATH raw)
            if(NOT IS_ABSOLUTE "${raw}")
                set(candidate "${file_dir}/${raw}")
                cmake_path(NORMAL_PATH candidate)
                if(EXISTS "${candidate}")
                    file(RELATIVE_PATH rel_candidate "${repo_root}" "${candidate}")
                    if(NOT rel_candidate MATCHES "^\\.\\.(/|$)")
                        set(raw "${rel_candidate}")
                    endif()
                endif()
            endif()
            string(TOLOWER "${raw}" raw_lower)
            list(APPEND result "${raw_lower}")
        else()
            report("${file}" "non-literal #include directive (macro or malformed include)" "${line}")
            set(offenders "${offenders}" PARENT_SCOPE)
        endif()
    endforeach()
    set(${out} "${result}" PARENT_SCOPE)
endfunction()

foreach(layer IN ITEMS objects ai carried config save input match)
    if(NOT IS_DIRECTORY "${GAME_DIR}/${layer}")
        continue()
    endif()
    file(GLOB_RECURSE sources "${GAME_DIR}/${layer}/*.h" "${GAME_DIR}/${layer}/*.cpp")
    foreach(file IN LISTS sources)
        file(READ "${file}" raw_text)
        strip_cpp_comments("${raw_text}" code)
        file_includes("${file}" "${code}" includes)
        get_filename_component(ext "${file}" EXT)
        string(TOLOWER "${ext}" ext)
        foreach(path IN LISTS includes)
            set(line "#include \"${path}\"")
            if(path MATCHES "^game/states/")
                report("${file}" "${layer}/ includes a states/ header" "${line}")
            endif()
            if(layer STREQUAL "objects" AND ext STREQUAL ".h"
               AND path MATCHES "^game/config/presentation/"
               AND NOT path STREQUAL "game/config/presentation/presentation_match.h")
                report("${file}" "objects/ header includes a presentation header beyond presentation_match.h" "${line}")
            endif()
            if(layer STREQUAL "ai" AND path MATCHES "^game/config/presentation/")
                report("${file}" "ai/ includes a presentation header" "${line}")
            endif()
            if(layer STREQUAL "carried" AND path MATCHES "^game/"
               AND NOT path STREQUAL "game/pch.h"
               AND NOT path MATCHES "^game/carried/")
                report("${file}" "carried/ includes the game beyond pch.h" "${line}")
            endif()
            if(layer STREQUAL "ai" AND path MATCHES "^game/objects/(.+)$")
                list(FIND AI_OBJECTS_ALLOWED "${CMAKE_MATCH_1}" allowed)
                if(allowed EQUAL -1)
                    report("${file}"
                        "ai/ includes an objects/ header outside its value-header allowlist"
                        "${line}")
                endif()
            endif()
            if((layer STREQUAL "objects" OR layer STREQUAL "ai" OR layer STREQUAL "carried")
               AND path STREQUAL "game/debug/debug_director.h")
                report("${file}" "${layer}/ includes debug_director.h (which names GameData)" "${line}")
            endif()
        endforeach()

        # GameData in code (comments and string literals stripped).
        strip_cpp_comments("${raw_text}" code_no_strings BLANK_STRINGS)
        if(code_no_strings MATCHES "(^|[^A-Za-z0-9_])GameData([^A-Za-z0-9_]|$)")
            report("${file}" "${layer}/ names GameData" "GameData")
        endif()
    endforeach()
endforeach()

file(GLOB_RECURSE game_sources "${GAME_DIR}/*.h" "${GAME_DIR}/*.cpp")
foreach(file IN LISTS game_sources)
    file(RELATIVE_PATH relative "${GAME_DIR}" "${file}")
    string(TOLOWER "${relative}" relative_lower)
    if(relative_lower MATCHES "^debug/")
        continue()
    endif()
    file(READ "${file}" raw_text)
    string(TOLOWER "${raw_text}" raw_lower)
    if(NOT raw_lower MATCHES "debug[/\\\\]")
        continue()
    endif()
    strip_cpp_comments("${raw_text}" code)
    file_includes("${file}" "${code}" includes)
    foreach(path IN LISTS includes)
        if(path MATCHES "^game/debug/(.+)$")
            list(FIND DEBUG_SEAM "${CMAKE_MATCH_1}" allowed)
            if(allowed EQUAL -1)
                report("${file}"
                    "reaches game/debug/ outside its seam headers"
                    "#include \"${path}\"")
            endif()
        endif()
    endforeach()
endforeach()

# game/config/paint_fill_json.h is shared with the standalone editor and must
# remain engine-free (stdlib, rapidjson and game/contracts/ only).
set(paint_fill_json "${GAME_DIR}/config/paint_fill_json.h")
if(EXISTS "${paint_fill_json}")
    file(READ "${paint_fill_json}" pf_raw)
    strip_cpp_comments("${pf_raw}" pf_code)
    file_includes("${paint_fill_json}" "${pf_code}" pf_includes)
    foreach(path IN LISTS pf_includes)
        if(path MATCHES "^[a-z_0-9]+$")
            continue()
        endif()
        if(path MATCHES "^rapidjson/.+\\.h$")
            continue()
        endif()
        if(path MATCHES "^game/contracts/([a-z0-9_/]+\\.h)$"
           AND EXISTS "${GAME_DIR}/contracts/${CMAKE_MATCH_1}")
            continue()
        endif()
        report("${paint_fill_json}"
            "paint_fill_json.h must remain engine-free (stdlib, rapidjson and game/contracts/ only)"
            "#include \"${path}\"")
    endforeach()
endif()

if(offenders)
    message(FATAL_ERROR
        "game/ breaks a layering rule (docs/architecture.md, \"Dependency "
        "direction\"):${offenders}")
endif()
