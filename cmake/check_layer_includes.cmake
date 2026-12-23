# Holds game/ to the layering facts docs/architecture.md lists under
# "Dependency direction" (AGENTS.md, "Architecture"):
#
#   - nothing in objects/, ai/ or carried/ includes a states/ header;
#   - carried/ includes nothing in the game but the precompiled header and
#     its own headers;
#   - ai/ reaches objects/ only through the value headers and the
#     paintable_object.h interface named in AI_OBJECTS_ALLOWED below;
#   - objects/ headers include at most presentation_match.h from config/presentation/, and ai/ headers include none;
#   - objects/, ai/ and carried/ never name GameData in code (comments may);
#   - outside game/debug/, the developer tools are reached only through the
#     three seam headers and dev_tools.h.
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

# Strip // and /* ... */ comments in one left-to-right pass while respecting
# double-quoted string literals so // ... /* never hides code below.
function(strip_comments text out)
    set(result "")
    while(TRUE)
        string(FIND "${text}" "//" pos_line)
        string(FIND "${text}" "/*" pos_block)
        string(FIND "${text}" "\"" pos_quote)
        set(kind "none")
        set(best -1)
        foreach(candidate IN ITEMS "line:${pos_line}" "block:${pos_block}" "quote:${pos_quote}")
            string(REPLACE ":" ";" pair "${candidate}")
            list(GET pair 0 ckind)
            list(GET pair 1 cpos)
            if(cpos GREATER_EQUAL 0 AND (best EQUAL -1 OR cpos LESS best))
                set(best ${cpos})
                set(kind "${ckind}")
            endif()
        endforeach()
        if(kind STREQUAL "none")
            string(APPEND result "${text}")
            break()
        endif()
        string(SUBSTRING "${text}" 0 ${best} before)
        string(APPEND result "${before}")
        if(kind STREQUAL "line")
            math(EXPR after "${best} + 2")
            string(SUBSTRING "${text}" ${after} -1 text)
            string(FIND "${text}" "\n" nl)
            if(nl EQUAL -1)
                break()
            endif()
            string(SUBSTRING "${text}" ${nl} -1 text)
        elseif(kind STREQUAL "block")
            math(EXPR after "${best} + 2")
            string(SUBSTRING "${text}" ${after} -1 text)
            string(FIND "${text}" "*/" close)
            if(close EQUAL -1)
                break()
            endif()
            math(EXPR after_close "${close} + 2")
            string(SUBSTRING "${text}" ${after_close} -1 text)
        else()
            string(APPEND result "\"")
            math(EXPR after "${best} + 1")
            string(SUBSTRING "${text}" ${after} -1 text)
            while(TRUE)
                string(FIND "${text}" "\"" qend)
                if(qend EQUAL -1)
                    string(APPEND result "${text}")
                    set(text "")
                    break()
                endif()
                # Count preceding backslashes to skip escaped quotes.
                set(bs 0)
                math(EXPR scan "${qend} - 1")
                while(scan GREATER_EQUAL 0)
                    string(SUBSTRING "${text}" ${scan} 1 ch)
                    if(ch STREQUAL "\\")
                        math(EXPR bs "${bs} + 1")
                        math(EXPR scan "${scan} - 1")
                    else()
                        break()
                    endif()
                endwhile()
                math(EXPR copy_len "${qend} + 1")
                string(SUBSTRING "${text}" 0 ${copy_len} chunk)
                string(APPEND result "${chunk}")
                string(SUBSTRING "${text}" ${copy_len} -1 text)
                math(EXPR odd "${bs} % 2")
                if(odd EQUAL 0)
                    break()
                endif()
            endwhile()
        endif()
    endwhile()
    set(${out} "${result}" PARENT_SCOPE)
endfunction()

# The normalized quoted or angle-bracket includes of one file (comments ignored).
function(file_includes file code out)
    get_filename_component(file_dir "${file}" DIRECTORY)
    get_filename_component(repo_root "${GAME_DIR}/.." ABSOLUTE)
    string(REPLACE "\r" "" clean "${code}")
    string(REPLACE ";" "\\;" clean "${clean}")
    string(REPLACE "\n" ";" lines "${clean}")
    set(result "")
    foreach(line IN LISTS lines)
        if(line MATCHES "${include_regex}")
            set(raw "${CMAKE_MATCH_1}")
            if(raw MATCHES "\\.\\.")
                cmake_path(NORMAL_PATH raw)
                if(NOT IS_ABSOLUTE "${raw}")
                    set(candidate "${file_dir}/${raw}")
                    cmake_path(NORMAL_PATH candidate)
                    if(EXISTS "${candidate}")
                        file(RELATIVE_PATH raw "${repo_root}" "${candidate}")
                    endif()
                endif()
            endif()
            list(APPEND result "${raw}")
        endif()
    endforeach()
    set(${out} "${result}" PARENT_SCOPE)
endfunction()

foreach(layer IN ITEMS objects ai carried)
    file(GLOB_RECURSE sources "${GAME_DIR}/${layer}/*.h" "${GAME_DIR}/${layer}/*.cpp")
    foreach(file IN LISTS sources)
        file(READ "${file}" raw_text)
        strip_comments("${raw_text}" code)
        file_includes("${file}" "${code}" includes)
        get_filename_component(ext "${file}" EXT)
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
            if(layer STREQUAL "ai" AND ext STREQUAL ".h"
               AND path MATCHES "^game/config/presentation/")
                report("${file}" "ai/ header includes a presentation header" "${line}")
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
        endforeach()

        # GameData in code (comments already stripped).
        if(code MATCHES "(^|[^A-Za-z0-9_])GameData([^A-Za-z0-9_]|$)")
            report("${file}" "${layer}/ names GameData" "GameData")
        endif()
    endforeach()
endforeach()

file(GLOB_RECURSE game_sources "${GAME_DIR}/*.h" "${GAME_DIR}/*.cpp")
foreach(file IN LISTS game_sources)
    file(RELATIVE_PATH relative "${GAME_DIR}" "${file}")
    if(relative MATCHES "^debug/")
        continue()
    endif()
    file(READ "${file}" raw_text)
    if(NOT raw_text MATCHES "debug/")
        continue()
    endif()
    strip_comments("${raw_text}" code)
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

if(offenders)
    message(FATAL_ERROR
        "game/ breaks a layering rule (docs/architecture.md, \"Dependency "
        "direction\"):${offenders}")
endif()
