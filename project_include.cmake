# dgx-ui: descriptions of dgx_ui_load.h made C at build time, appearances of dgx_ui_appearance.h too, and the loader's
# tables of a names file.
#
# ESP-IDF includes this file before the CMakeLists of every component, so a component, the program's main among them,
# asks for them in its own CMakeLists, after idf_component_register():
#
#     dgx_ui_names(vocab.txt HEADERS program.h)                        # vocab.c, vocab.h: const dgx_ui_load_names_t vocab_names
#     dgx_ui_tree(settings.json NAMES vocab.txt HEADERS program.h)     # settings.c, settings.h: <name>_add() of the tree named inside
#     dgx_ui_tree(pages/sound.json PREFIX volume NAMES vocab.txt)      # sound.c, sound.h: volume_add()
#     dgx_ui_appearance(day.json NAMES vocab.txt)                       # day.c, day.h: <name>_appearance of the one named inside
#     dgx_ui_tree(settings.json APPEARANCE day.json NAMES vocab.txt)   # its looks and styles the appearance's first
#     dgx_ui_names(vocab.txt APPEARANCE day.json)                      # vocab_names with the appearance's first
#     dgx_ui_texts(body_texts body)                                    # the texts of the pages drawn in the font body, for DGX:
#     dgx_font_need(body SIZE 16px POSTSCRIPT DejaVuSans TEXTS ${body_texts})
#
# An appearance is made before the trees and tables made on it, in their component or in one it requires: they name
# its arrays and are compiled against its header, whose stamp of its names holds them to the very appearance.
# Each is made by tools/dgx_ui_c (tools/README.md) into the build directory of the component that asks, compiled into
# it, and its header is on the component's own include path, with the directory of each header HEADERS names: the
# program's headers that declare what the names file's expressions lead to. A tree's files are named by PREFIX, else
# by the description's file; its C by PREFIX, else by the tree's name inside it, which the tool reads when it makes
# them, so CMake opens no description and an edit of one makes its files again with no new configure. The tables'
# files and C are named by PREFIX, else by the names file's own name, which must then be a name of C.
#
# The tool is built once for the project, from its source in dgx-ui and DGX's headers, by the computer's C compiler
# (tools/dgx_ui_c.py): a project that asks for nothing builds nothing and needs nothing of the computer. It is built
# again, and every file made again after it, when its source changes. Paths are taken from the CMakeLists that gives
# them.

set(DGX_UI_COMPONENT_DIR "${COMPONENT_DIR}")
# the font of the icons dgx-ui brings, Material Symbols Rounded filled (icons/README.md), for a need of DGX:
#     dgx_ui_texts(icons_texts icons ICONS)   # ICONS: of the texts their icons alone
#     dgx_font_need(icons SOURCE ${DGX_UI_ICONS_FONT} SIZE 40px BITS 4 TEXTS ${icons_texts})
# and the names of its icons in C, DGX_UI_ICON_<NAME> of dgx_ui_icons.h; the icons the program writes, which no page
# shows, by their names: dgx_ui_icons(<variable> <name>...), a file of their characters for TEXTS
#     dgx_ui_icons(icons_more wifi wifi_off settings)
#     dgx_font_need(icons SOURCE ${DGX_UI_ICONS_FONT} SIZE 40px BITS 4 TEXTS ${icons_texts} ${icons_more})
set(DGX_UI_ICONS_FONT "${COMPONENT_DIR}/icons/MaterialSymbolsRounded-Fill.ttf")

function(_dgx_ui_absolute out path)
    get_filename_component(abs "${path}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_LIST_DIR}")
    set(${out} "${abs}" PARENT_SCOPE)
endfunction()

# the tool, its rule made by the first call of the project; its path, and the target that builds it
function(_dgx_ui_c_rule out)
    get_property(binary GLOBAL PROPERTY DGX_UI_C_BINARY)
    if(NOT binary)
        idf_build_get_property(python PYTHON)
        idf_component_get_property(dgx_dir jef-sure__dgx COMPONENT_DIR)
        set(dir "${CMAKE_BINARY_DIR}/dgx_ui_c")
        set(binary "${dir}/dgx_ui_c")
        if(CMAKE_HOST_WIN32)
            set(binary "${binary}.exe")
        endif()
        set(tool_sources "${DGX_UI_COMPONENT_DIR}/tools/dgx_ui_c.py" "${DGX_UI_COMPONENT_DIR}/tools/dgx_ui_c.c" "${DGX_UI_COMPONENT_DIR}/tools/dgx_ui_names.c"
                         "${DGX_UI_COMPONENT_DIR}/tools/dgx_ui_names.h")
        foreach(name dgx_ui.c dgx_ui_text.c dgx_ui_rect.c dgx_ui_msg.c dgx_ui_load.c dgx_ui_tick.c dgx_ui_json.c dgx_ui_read.c dgx_ui_appearance.c dgx_ui_params.c dgx_ui_scroll.c)
            list(APPEND tool_sources "${DGX_UI_COMPONENT_DIR}/src/${name}")
        endforeach()
        list(APPEND tool_sources "${dgx_dir}/src/vscreen/image_file.c")
        file(GLOB headers "${DGX_UI_COMPONENT_DIR}/include/*.h" "${DGX_UI_COMPONENT_DIR}/src/*.h")
        add_custom_command(OUTPUT "${binary}"
            COMMAND ${python} "${DGX_UI_COMPONENT_DIR}/tools/dgx_ui_c.py" "${dgx_dir}" "${dir}"
            DEPENDS ${tool_sources} ${headers} "${dgx_dir}/include/dgx_colors.h"
            COMMENT "dgx-ui: dgx_ui_c built for the computer"
            VERBATIM)
        add_custom_target(dgx_ui_c_built DEPENDS "${binary}")
        set_property(GLOBAL PROPERTY DGX_UI_C_BINARY "${binary}")
    endif()
    set(${out} "${binary}" PARENT_SCOPE)
endfunction()

# the files' name, once in the component's directory; the prefix, once in the project
function(_dgx_ui_claim call files prefix source)
    get_property(names DIRECTORY PROPERTY DGX_UI_MADE_NAMES)
    get_property(sources DIRECTORY PROPERTY DGX_UI_MADE_SOURCES)
    list(FIND names "${files}" at)
    if(NOT at EQUAL -1)
        list(GET sources ${at} other)
        message(FATAL_ERROR "${call}: ${files}.c and ${files}.h are made of ${other} already in this component: give one of them a PREFIX")
    endif()
    set_property(DIRECTORY APPEND PROPERTY DGX_UI_MADE_NAMES "${files}")
    set_property(DIRECTORY APPEND PROPERTY DGX_UI_MADE_SOURCES "${source}")
    if(prefix)
        get_property(prefixes GLOBAL PROPERTY DGX_UI_PREFIXES)
        get_property(owners GLOBAL PROPERTY DGX_UI_PREFIX_OWNERS)
        list(FIND prefixes "${prefix}" at)
        if(NOT at EQUAL -1)
            list(GET owners ${at} other)
            message(FATAL_ERROR "${call}: the prefix ${prefix} is taken already, by ${other}: two of it would collide at link")
        endif()
        set_property(GLOBAL APPEND PROPERTY DGX_UI_PREFIXES "${prefix}")
        set_property(GLOBAL APPEND PROPERTY DGX_UI_PREFIX_OWNERS "${source} of ${COMPONENT_NAME}")
    endif()
endfunction()

# a prefix of C that is not the libraries'
function(_dgx_ui_check_prefix call prefix what)
    if(NOT prefix MATCHES "^[A-Za-z_][A-Za-z0-9_]*$")
        message(FATAL_ERROR "${call}: ${what} \"${prefix}\" is not a name of C${ARGN}")
    endif()
    if(prefix MATCHES "^dgx_")
        message(FATAL_ERROR "${call}: ${what} \"${prefix}\" begins with dgx_, as the libraries' names and headers do${ARGN}")
    endif()
endfunction()

# the pictures of files of DGX a names file names, picture <name> @<asset>: the files DGX's build makes of them, which the
# made C reads and waits for; the component asks for the targets of DGX's rules once they are all made (below)
function(_dgx_ui_pictures_of names_file depends_out)
    file(STRINGS "${names_file}" lines REGEX "^[ \t]*picture[ \t]+[^ \t#]+[ \t]+@")
    set(depends "")
    foreach(line IN LISTS lines)
        if(line MATCHES "^[ \t]*picture[ \t]+[^ \t#]+[ \t]+@([A-Za-z_][A-Za-z0-9_]*)")
            list(APPEND depends "${CMAKE_BINARY_DIR}/dgx_images/${CMAKE_MATCH_1}.dgxi")
        endif()
    endforeach()
    set_property(GLOBAL APPEND PROPERTY DGX_UI_PICTURE_USERS "${COMPONENT_LIB}")
    set_property(GLOBAL APPEND PROPERTY DGX_UI_PICTURE_NAMES "${names_file}")
    set(${depends_out} "${depends}" PARENT_SCOPE)
endfunction()

# the rule that makes two files, compiled into the component that asks; a tree and an appearance a third, dgx_ui_program/<files>.h,
# what they name of the program's declared (program TRUE)
function(_dgx_ui_made call files source args depends headers comment program)
    _dgx_ui_c_rule(binary)
    set(out "${CMAKE_CURRENT_BINARY_DIR}/dgx_ui_made")
    file(MAKE_DIRECTORY "${out}")
    set(include_dirs "${out}")
    set(header_args "")
    foreach(header IN LISTS headers)
        _dgx_ui_absolute(abs "${header}")
        get_filename_component(dir "${abs}" DIRECTORY)
        get_filename_component(name "${abs}" NAME)
        list(APPEND header_args -i "${name}")
        list(APPEND include_dirs "${dir}")
    endforeach()
    # the options first, the description last; the folder of DGX's files of pictures for a names file's @<asset>
    set(outputs "${out}/${files}.c" "${out}/${files}.h")
    if(program)
        list(APPEND outputs "${out}/dgx_ui_program/${files}.h")
    endif()
    add_custom_command(OUTPUT ${outputs}
        COMMAND "${binary}" -d "${out}" -f "${files}" -g "${CMAKE_BINARY_DIR}/dgx_images" ${header_args} ${args}
        DEPENDS "${binary}" "${source}" ${depends}
        COMMENT "dgx-ui: ${comment}"
        VERBATIM)
    target_sources(${COMPONENT_LIB} PRIVATE "${out}/${files}.c")
    list(REMOVE_DUPLICATES include_dirs)
    target_include_directories(${COMPONENT_LIB} PRIVATE ${include_dirs})
    add_dependencies(${COMPONENT_LIB} dgx_ui_c_built)
endfunction()

# what a tree or tables made on an appearance take of it: the options of dgx_ui_c, the files it depends on, the
# directory of its header and its target, known once dgx_ui_appearance() made it
function(_dgx_ui_appearance_of call appearance args_out depends_out dir_out target_out)
    _dgx_ui_absolute(source "${appearance}")
    get_property(files GLOBAL PROPERTY "DGX_UI_APPEARANCE_FILES:${source}")
    if(NOT files)
        message(FATAL_ERROR "${call}: ${appearance} is not made by dgx_ui_appearance() before: call it in this component or in one it requires")
    endif()
    get_property(prefix GLOBAL PROPERTY "DGX_UI_APPEARANCE_PREFIX:${source}")
    get_property(names GLOBAL PROPERTY "DGX_UI_APPEARANCE_NAMES:${source}")
    get_property(dir GLOBAL PROPERTY "DGX_UI_APPEARANCE_DIR:${source}")
    get_property(target GLOBAL PROPERTY "DGX_UI_APPEARANCE_TARGET:${source}")
    set(args -a "${source}" -af "${files}")
    set(depends "${source}")
    if(prefix)
        list(APPEND args -ap "${prefix}")
    endif()
    if(names)
        list(APPEND args -an "${names}")
        list(APPEND depends "${names}")
    endif()
    set(${args_out} "${args}" PARENT_SCOPE)
    set(${depends_out} "${depends}" PARENT_SCOPE)
    set(${dir_out} "${dir}" PARENT_SCOPE)
    set(${target_out} "${target}" PARENT_SCOPE)
endfunction()

# the component of a call made on an appearance: its header on the include path, the appearance made first
function(_dgx_ui_on_appearance dir target)
    target_include_directories(${COMPONENT_LIB} PRIVATE "${dir}")
    add_dependencies(${COMPONENT_LIB} ${target})
endfunction()

# An appearance made C: dgx_ui_appearance(<appearance> [PREFIX <prefix>] [NAMES <names file>] [HEADERS <header>...])
function(dgx_ui_appearance appearance)
    set(call "dgx_ui_appearance(${appearance})")
    cmake_parse_arguments(PARSE_ARGV 1 A "" "PREFIX;NAMES" "HEADERS")
    if(A_UNPARSED_ARGUMENTS OR A_KEYWORDS_MISSING_VALUES)
        list(JOIN A_UNPARSED_ARGUMENTS " " words)
        message(FATAL_ERROR "${call}: \"${words}${A_KEYWORDS_MISSING_VALUES}\" not understood: PREFIX <prefix>, NAMES <names file>, HEADERS <header>...")
    endif()
    _dgx_ui_absolute(source "${appearance}")
    set(args "")
    if(DEFINED A_PREFIX)
        _dgx_ui_check_prefix("${call}" "${A_PREFIX}" "PREFIX")
        set(files "${A_PREFIX}")
        list(APPEND args -p "${A_PREFIX}")
    else()
        get_filename_component(files "${source}" NAME_WLE)
        if(NOT files MATCHES "^[A-Za-z0-9_][A-Za-z0-9_.-]*$")
            message(FATAL_ERROR "${call}: \"${files}\" is no name for the files made: give the appearance a PREFIX")
        endif()
    endif()
    _dgx_ui_claim("${call}" "${files}" "${A_PREFIX}" "${appearance}")
    set(depends "")
    set(names "")
    if(DEFINED A_NAMES)
        _dgx_ui_absolute(names "${A_NAMES}")
        list(APPEND args -n "${names}")
        list(APPEND depends "${names}")
    endif()
    list(APPEND args -A "${source}")
    _dgx_ui_made("${call}" "${files}" "${source}" "${args}" "${depends}" "${A_HEADERS}" "${appearance} made C, ${files}.c and ${files}.h" TRUE)
    # known to the trees and tables made on it: a target of its files, which their components wait for
    set(out "${CMAKE_CURRENT_BINARY_DIR}/dgx_ui_made")
    string(MAKE_C_IDENTIFIER "dgx_ui_appearance_${COMPONENT_NAME}_${files}" target)
    add_custom_target(${target} DEPENDS "${out}/${files}.c" "${out}/${files}.h")
    # one target builds the tool and one the files, the others wait for them: make runs a rule of each that names them
    add_dependencies(${target} dgx_ui_c_built)
    add_dependencies(${COMPONENT_LIB} ${target})
    set_property(GLOBAL PROPERTY "DGX_UI_APPEARANCE_FILES:${source}" "${files}")
    set_property(GLOBAL PROPERTY "DGX_UI_APPEARANCE_PREFIX:${source}" "${A_PREFIX}")
    set_property(GLOBAL PROPERTY "DGX_UI_APPEARANCE_NAMES:${source}" "${names}")
    set_property(GLOBAL PROPERTY "DGX_UI_APPEARANCE_DIR:${source}" "${out}")
    set_property(GLOBAL PROPERTY "DGX_UI_APPEARANCE_TARGET:${source}" "${target}")
endfunction()

# A description made C: dgx_ui_tree(<description> [PREFIX <prefix>] [NAMES <names file>] [APPEARANCE <appearance>]
# [HEADERS <header>...])
function(dgx_ui_tree description)
    set(call "dgx_ui_tree(${description})")
    cmake_parse_arguments(PARSE_ARGV 1 T "" "PREFIX;NAMES;APPEARANCE" "HEADERS")
    if(T_UNPARSED_ARGUMENTS OR T_KEYWORDS_MISSING_VALUES)
        list(JOIN T_UNPARSED_ARGUMENTS " " words)
        message(FATAL_ERROR "${call}: \"${words}${T_KEYWORDS_MISSING_VALUES}\" not understood: PREFIX <prefix>, NAMES <names file>, APPEARANCE <appearance>, HEADERS <header>...")
    endif()
    _dgx_ui_absolute(source "${description}")
    set(args "")
    if(DEFINED T_PREFIX)
        _dgx_ui_check_prefix("${call}" "${T_PREFIX}" "PREFIX")
        set(files "${T_PREFIX}")
        list(APPEND args -p "${T_PREFIX}")
    else()
        get_filename_component(files "${source}" NAME_WLE)
        if(NOT files MATCHES "^[A-Za-z0-9_][A-Za-z0-9_.-]*$")
            message(FATAL_ERROR "${call}: \"${files}\" is no name for the files made: give the tree a PREFIX")
        endif()
    endif()
    _dgx_ui_claim("${call}" "${files}" "${T_PREFIX}" "${description}")
    set(depends "")
    if(DEFINED T_NAMES)
        _dgx_ui_absolute(names "${T_NAMES}")
        list(APPEND args -n "${names}")
        list(APPEND depends "${names}")
        _dgx_ui_pictures_of("${names}" pictures)
        list(APPEND depends ${pictures})
    endif()
    if(DEFINED T_APPEARANCE)
        _dgx_ui_appearance_of("${call}" "${T_APPEARANCE}" appearance_args appearance_depends appearance_dir appearance_target)
        list(APPEND args ${appearance_args})
        list(APPEND depends ${appearance_depends})
    endif()
    list(APPEND args "${source}")
    _dgx_ui_made("${call}" "${files}" "${source}" "${args}" "${depends}" "${T_HEADERS}" "${description} made C, ${files}.c and ${files}.h" TRUE)
    if(DEFINED T_APPEARANCE)
        _dgx_ui_on_appearance("${appearance_dir}" "${appearance_target}")
    endif()
    # known to dgx_ui_texts(): the page, and the appearance its texts are drawn by
    _dgx_ui_texts_page("${source}" "${T_APPEARANCE}")
endfunction()

# A page known to dgx_ui_texts(), its texts drawn by the appearance given ("" none): of dgx_ui_tree() and of
# dgx_ui_tcl_page(), whose page a program in Tcl draws as one in C.
function(_dgx_ui_texts_page source appearance)
    set(page -p "${source}")
    set(page_depends "${source}")
    if(appearance)
        _dgx_ui_absolute(look "${appearance}")
        get_property(look_names GLOBAL PROPERTY "DGX_UI_APPEARANCE_NAMES:${look}")
        list(APPEND page -a "${look}")
        list(APPEND page_depends "${look}")
        if(look_names)
            list(APPEND page -an "${look_names}")
            list(APPEND page_depends "${look_names}")
        endif()
    endif()
    set_property(GLOBAL APPEND PROPERTY DGX_UI_TEXTS_PAGES ${page})
    set_property(GLOBAL APPEND PROPERTY DGX_UI_TEXTS_DEPENDS ${page_depends})
endfunction()

# The texts the project's pages draw in one font: dgx_ui_texts(<variable> <font>), the variable set to a file of them,
# which a need of DGX takes: dgx_font_need(<font> ... TEXTS ${<variable>}). The font is the name of that need. The file is
# made when the program is built, of every page given to dgx_ui_tree() or dgx_ui_tcl_page(), before this call or after it, by
# tools/dgx_ui_texts.py; a page edited makes it again with no new configure, and the fonts only when the texts changed.
function(dgx_ui_texts variable)
    set(call "dgx_ui_texts(${variable} ${ARGN})")
    if(NOT (ARGC EQUAL 2 OR (ARGC EQUAL 3 AND ARGV2 STREQUAL "ICONS")) OR NOT variable MATCHES "^[A-Za-z_][A-Za-z0-9_]*$"
       OR NOT ARGV1 MATCHES "^[A-Za-z_][A-Za-z0-9_]*$")
        message(FATAL_ERROR "${call}: a variable and the name of a font, of the dgx_font_need() that takes the texts, and ICONS "
                            "for a font of icons")
    endif()
    if(ARGC EQUAL 3) # a font of icons takes of the texts their icons alone, the characters of the private use area
        set_property(GLOBAL APPEND PROPERTY DGX_UI_TEXTS_ICONS "${ARGV1}")
    endif()
    set(out "${CMAKE_BINARY_DIR}/dgx_ui_texts")
    set(texts "${out}/${ARGV1}.txt")
    file(MAKE_DIRECTORY "${out}")
    if(NOT EXISTS "${texts}") # DGX asks that a file of TEXTS is there
        file(WRITE "${texts}" "")
    endif()
    set_property(GLOBAL APPEND PROPERTY DGX_UI_TEXTS_FONTS "${ARGV1}")
    set(${variable} "${texts}" PARENT_SCOPE)
endfunction()

# The icons a program writes, by their names of icons/material_symbols.codepoints: the variable set to a file of their
# characters, written at the configure when it changes, for TEXTS of a need of the font of the icons. A name the icons
# have not stops the configure.
function(dgx_ui_icons variable)
    string(JOIN " " call "dgx_ui_icons(${variable}" ${ARGN})
    string(APPEND call ")")
    if(ARGC LESS 2 OR NOT variable MATCHES "^[A-Za-z_][A-Za-z0-9_]*$")
        message(FATAL_ERROR "${call}: a variable and the names of icons")
    endif()
    get_property(names GLOBAL PROPERTY DGX_UI_ICON_NAMES)
    if(NOT names)
        file(STRINGS "${DGX_UI_COMPONENT_DIR}/icons/material_symbols.codepoints" lines REGEX "^[a-z0-9_]+ [0-9a-f]+$")
        set(names "")
        set(codes "")
        foreach(line IN LISTS lines)
            string(REPLACE " " ";" words "${line}")
            list(GET words 0 name)
            list(GET words 1 code)
            list(APPEND names "${name}")
            list(APPEND codes "${code}")
        endforeach()
        set_property(GLOBAL PROPERTY DGX_UI_ICON_NAMES "${names}")
        set_property(GLOBAL PROPERTY DGX_UI_ICON_CODES "${codes}")
    endif()
    get_property(codes GLOBAL PROPERTY DGX_UI_ICON_CODES)
    set(text "")
    foreach(name IN LISTS ARGN)
        list(FIND names "${name}" at)
        if(at LESS 0)
            message(FATAL_ERROR "${call}: ${name}: no icon of that name in icons/material_symbols.codepoints of dgx-ui")
        endif()
        list(GET codes ${at} code)
        math(EXPR point "0x${code}")
        # the character in UTF-8: the icons lie at U+E000 and above, of three bytes, or past U+FFFF, of four
        if(point LESS 65536)
            math(EXPR b1 "224 + (${point} >> 12)")
            math(EXPR b2 "128 + ((${point} >> 6) & 63)")
            math(EXPR b3 "128 + (${point} & 63)")
            string(ASCII ${b1} ${b2} ${b3} character)
        else()
            math(EXPR b1 "240 + (${point} >> 18)")
            math(EXPR b2 "128 + ((${point} >> 12) & 63)")
            math(EXPR b3 "128 + ((${point} >> 6) & 63)")
            math(EXPR b4 "128 + (${point} & 63)")
            string(ASCII ${b1} ${b2} ${b3} ${b4} character)
        endif()
        string(APPEND text "${character}")
    endforeach()
    set(out "${CMAKE_BINARY_DIR}/dgx_ui_icons/${variable}.txt")
    set(old "")
    if(EXISTS "${out}")
        file(READ "${out}" old)
    endif()
    if(NOT old STREQUAL "${text}\n")
        file(WRITE "${out}" "${text}\n")
    endif()
    set(${variable} "${out}" PARENT_SCOPE)
endfunction()

# A page of JSON as a procedure of Tcl for the commands of dgx-ui (tools/dgx_ui_tcl_page.py): dgx_ui_tcl_page(<page.json>
# [APPEARANCE <appearance.json>]) makes <build>/dgx_ui_tcl/<name>.tcl, <name> the page's file's, at the configure, and
# again at one after the page or the appearance changed; its path in the variable <name>_tcl_page. The procedure loads
# the page as dgx-ui loads one and takes up its widgets of ids: given first to dgx_tcl_need(), so that it is defined
# when the program's script calls it, the module named by it:
#
#     dgx_ui_tcl_page(thermostat.json APPEARANCE thermostat_look.json)
#     dgx_tcl_need(${thermostat_tcl_page} code.tcl)                  # dgx_asset_thermostat
function(dgx_ui_tcl_page page)
    cmake_parse_arguments(PARSE_ARGV 1 T "" "APPEARANCE" "")
    if(T_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "dgx_ui_tcl_page(${page}): unknown words ${T_UNPARSED_ARGUMENTS}; expected APPEARANCE <file>")
    endif()
    _dgx_ui_absolute(source "${page}")
    get_filename_component(name "${source}" NAME_WE)
    set(out "${CMAKE_CURRENT_BINARY_DIR}/dgx_ui_tcl/${name}.tcl")
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/dgx_ui_tcl")
    idf_build_get_property(python PYTHON)
    set(command ${python} "${DGX_UI_COMPONENT_DIR}/tools/dgx_ui_tcl_page.py" "${source}" "${out}")
    set(depends "${source}")
    if(T_APPEARANCE)
        _dgx_ui_absolute(look "${T_APPEARANCE}")
        list(APPEND command "${look}")
        list(APPEND depends "${look}")
    endif()
    execute_process(COMMAND ${command} RESULT_VARIABLE failed ERROR_VARIABLE said)
    if(failed)
        message(FATAL_ERROR "dgx_ui_tcl_page(${page}): ${said}")
    endif()
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${depends} "${DGX_UI_COMPONENT_DIR}/tools/dgx_ui_tcl_page.py")
    _dgx_ui_texts_page("${source}" "${T_APPEARANCE}") # its texts, for dgx_ui_texts(), as a page of dgx_ui_tree() gives them
    set(${name}_tcl_page "${out}" PARENT_SCOPE)
endfunction()

# A program in Tcl: dgx_ui_tcl_program(<script> [LOOK <appearance>] [PAGE <page>...]), after idf_component_register()
# of a component whose main.c is the one line #include "dgx_ui_tcl_main.h":
#
#     idf_component_register(SRCS "main.c")
#     dgx_ui_tcl_program(app.tcl)                           # the appearance dgx-ui brings, no page of JSON
#     dgx_ui_tcl_program(app.tcl LOOK look.json PAGE app.json)
#
# The appearance is made C, LOOK's or else looks/default_look.json of dgx-ui; each page a procedure of Tcl, as
# dgx_ui_tcl_page() makes it; the procedures and the script compiled into one module by dgx_tcl_need(), the procedures
# first, so the module is named by the first of them, or by the script when there is no page. The names of the
# appearance and of the module go to main.c as definitions of the compiler. At the end of the CMakeLists, so that the
# lines after this call count too: every font the appearance's styles name and no dgx_ui_texts() asked for is needed
# with the texts of the pages and the lines of the script (dgx_ui_texts.py -s), in DejaVu Sans of 4 bits at the size of
# DGX_UI_TCL_FONT_SIZES or else 16pt; a need the CMakeLists declares itself, as the builder writes one, is left to it
# and given the script's lines through its dgx_ui_texts(). The scale of points, FIT 320 240 FRACTION, and the fonts as
# files, when the CMakeLists declares none.
set(DGX_UI_TCL_FONT_SIZES "text=16pt;small=13pt;mid=26pt;large=40pt")
set(DGX_UI_TCL_LETTERS "0123456789 .,:-+%°")
function(dgx_ui_tcl_program script)
    set(call "dgx_ui_tcl_program(${script} ${ARGN})")
    cmake_parse_arguments(PARSE_ARGV 1 T "" "LOOK" "PAGE")
    if(T_UNPARSED_ARGUMENTS OR T_KEYWORDS_MISSING_VALUES)
        list(JOIN T_UNPARSED_ARGUMENTS " " words)
        message(FATAL_ERROR "${call}: \"${words}${T_KEYWORDS_MISSING_VALUES}\" not understood: LOOK <appearance>, PAGE <page>...")
    endif()
    if(NOT COMPONENT_LIB)
        message(FATAL_ERROR "${call}: after idf_component_register() of its component")
    endif()
    if(NOT CONFIG_DGX_ENABLE_TCL)
        message(FATAL_ERROR "${call}: the interpreter of Tcl is off; add the line CONFIG_DGX_ENABLE_TCL=y to sdkconfig.defaults "
                            "and remove sdkconfig, or turn on DGX_ENABLE_TCL in the menu of DGX")
    endif()
    _dgx_ui_absolute(script_path "${script}")
    if(NOT EXISTS "${script_path}" OR IS_DIRECTORY "${script_path}")
        message(FATAL_ERROR "${call}: ${script}: no such file")
    endif()
    if(T_LOOK)
        set(look "${T_LOOK}")
    else()
        set(look "${DGX_UI_COMPONENT_DIR}/looks/default_look.json")
    endif()
    _dgx_ui_absolute(look_path "${look}")
    if(NOT EXISTS "${look_path}")
        message(FATAL_ERROR "${call}: ${look}: no such file")
    endif()
    dgx_ui_appearance("${look_path}")
    get_filename_component(look_files "${look_path}" NAME_WLE)
    set(procedures "")
    foreach(page IN LISTS T_PAGE)
        _dgx_ui_absolute(page_path "${page}")
        if(NOT EXISTS "${page_path}")
            message(FATAL_ERROR "${call}: ${page}: no such file")
        endif()
        dgx_ui_tcl_page("${page_path}" APPEARANCE "${look_path}")
        get_filename_component(page_name "${page_path}" NAME_WE)
        list(APPEND procedures "${${page_name}_tcl_page}")
    endforeach()
    dgx_tcl_need(${procedures} "${script_path}")
    set(first "${script_path}")
    if(procedures)
        list(GET procedures 0 first)
    endif()
    get_filename_component(module "${first}" NAME_WE)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE "DGX_UI_TCL_LOOK=${look_files}_appearance" "DGX_UI_TCL_LOOK_HEADER=\"${look_files}.h\""
                               "DGX_UI_TCL_MODULE=dgx_asset_${module}" "DGX_UI_TCL_MODULE_SIZE=dgx_asset_${module}_size")
    # the script's lines, for the texts of every font
    set_property(GLOBAL APPEND PROPERTY DGX_UI_TEXTS_PAGES -s "${script_path}")
    set_property(GLOBAL APPEND PROPERTY DGX_UI_TEXTS_DEPENDS "${script_path}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${look_path}")
    # the arguments of a deferred call are read when it runs: written into it now
    cmake_language(EVAL CODE "cmake_language(DEFER CALL _dgx_ui_tcl_fonts [==[${look_path}]==])")
endfunction()

# the fonts of a program in Tcl, at the end of its CMakeLists: what dgx_ui_tcl_program() says of them
function(_dgx_ui_tcl_fonts look_path)
    file(READ "${look_path}" look_text)
    string(JSON styles ERROR_VARIABLE no_styles GET "${look_text}" styles)
    set(fonts "")
    if(NOT no_styles)
        string(JSON style_count LENGTH "${styles}")
        if(style_count GREATER 0)
            math(EXPR last "${style_count} - 1")
            foreach(index RANGE ${last})
                string(JSON style_name MEMBER "${styles}" ${index})
                string(JSON variants ERROR_VARIABLE no_variants GET "${styles}" "${style_name}" fonts)
                if(no_variants)
                    continue()
                endif()
                string(JSON variant_count LENGTH "${variants}")
                if(variant_count EQUAL 0)
                    continue()
                endif()
                math(EXPR last_variant "${variant_count} - 1")
                foreach(variant_index RANGE ${last_variant})
                    string(JSON variant_type TYPE "${variants}" ${variant_index})
                    if(variant_type STREQUAL "STRING")
                        string(JSON font GET "${variants}" ${variant_index})
                    elseif(variant_type STREQUAL "OBJECT")
                        string(JSON font ERROR_VARIABLE no_font GET "${variants}" ${variant_index} font)
                        string(JSON hand ERROR_VARIABLE no_hand GET "${variants}" ${variant_index} hand)
                        if(no_font OR NOT no_hand) # a handwritten font is the program's own
                            continue()
                        endif()
                    else()
                        continue()
                    endif()
                    list(APPEND fonts "${font}")
                endforeach()
            endforeach()
        endif()
    endif()
    list(REMOVE_DUPLICATES fonts)
    get_property(asked GLOBAL PROPERTY DGX_UI_TEXTS_FONTS)
    get_property(needs GLOBAL PROPERTY DGX_FONT_NEEDS)
    foreach(font IN LISTS fonts)
        if(font IN_LIST asked OR NOT font MATCHES "^[A-Za-z_][A-Za-z0-9_]*$")
            continue()
        endif()
        set(declared FALSE) # a need of DGX the CMakeLists declares with no texts of dgx-ui: its own
        foreach(need IN LISTS needs)
            if(need MATCHES "^need ${font} ")
                set(declared TRUE)
            endif()
        endforeach()
        if(declared)
            continue()
        endif()
        set(size 16pt)
        foreach(pair IN LISTS DGX_UI_TCL_FONT_SIZES)
            if(pair MATCHES "^${font}=(.*)$")
                set(size "${CMAKE_MATCH_1}")
            endif()
        endforeach()
        dgx_ui_texts(texts "${font}")
        dgx_font_need(${font} SIZE ${size} BITS 4 POSTSCRIPT DejaVuSans TEXTS "${texts}" LETTERS "${DGX_UI_TCL_LETTERS}")
    endforeach()
    get_property(settings GLOBAL PROPERTY DGX_FONTS_SETTINGS)
    if(NOT settings MATCHES "(^|;)scale ")
        dgx_fonts_scale(FIT 320 240 FRACTION)
    endif()
    if(NOT "files" IN_LIST settings)
        dgx_fonts_files()
    endif()
endfunction()

# The program's own sources joined to the component, after idf_component_register(): dgx_ui_program(<source>...), each a
# path from the folder of the CMakeLists. A line the builder appends, where it would never edit SRCS.
function(dgx_ui_program)
    set(call "dgx_ui_program(${ARGN})")
    if(NOT ARGC)
        message(FATAL_ERROR "${call}: one source of C or more")
    endif()
    if(NOT COMPONENT_LIB)
        message(FATAL_ERROR "${call}: after idf_component_register() of the component it joins")
    endif()
    foreach(source IN LISTS ARGN)
        _dgx_ui_absolute(path "${source}")
        if(NOT EXISTS "${path}" OR IS_DIRECTORY "${path}")
            message(FATAL_ERROR "dgx_ui_program: ${source}: no such file")
        endif()
        target_sources(${COMPONENT_LIB} PRIVATE "${path}")
    endforeach()
endfunction()

# The loader's tables of a names file: dgx_ui_names(<names file> [PREFIX <prefix>] [APPEARANCE <appearance>]
# [HEADERS <header>...])
function(dgx_ui_names names_file)
    set(call "dgx_ui_names(${names_file})")
    cmake_parse_arguments(PARSE_ARGV 1 N "" "PREFIX;APPEARANCE" "HEADERS")
    if(N_UNPARSED_ARGUMENTS OR N_KEYWORDS_MISSING_VALUES)
        list(JOIN N_UNPARSED_ARGUMENTS " " words)
        message(FATAL_ERROR "${call}: \"${words}${N_KEYWORDS_MISSING_VALUES}\" not understood: PREFIX <prefix>, APPEARANCE <appearance>, HEADERS <header>...")
    endif()
    _dgx_ui_absolute(source "${names_file}")
    if(DEFINED N_PREFIX)
        set(prefix "${N_PREFIX}")
        _dgx_ui_check_prefix("${call}" "${prefix}" "PREFIX")
    else()
        get_filename_component(prefix "${source}" NAME_WLE)
        _dgx_ui_check_prefix("${call}" "${prefix}" "the names file's name" ": give its tables a PREFIX")
    endif()
    _dgx_ui_claim("${call}" "${prefix}" "${prefix}" "${names_file}")
    set(args -n "${source}")
    _dgx_ui_pictures_of("${source}" depends)
    if(DEFINED N_APPEARANCE)
        _dgx_ui_appearance_of("${call}" "${N_APPEARANCE}" appearance_args depends appearance_dir appearance_target)
        list(APPEND args ${appearance_args})
    endif()
    list(APPEND args -t "${prefix}")
    _dgx_ui_made("${call}" "${prefix}" "${source}" "${args}" "${depends}" "${N_HEADERS}" "${names_file} made the loader's tables, ${prefix}.c and ${prefix}.h" FALSE)
    if(DEFINED N_APPEARANCE)
        _dgx_ui_on_appearance("${appearance_dir}" "${appearance_target}")
    endif()
endfunction()

# The components whose made C reads pictures of files wait for DGX's rules that make the files and embed them,
# dgx_images_made and dgx_assets_made; and a names file of theirs that changes configures the project again, so that a
# line of an asset added is seen. DGX creates those rules in calls deferred to the end of the configure step, and which
# of the two files is included first is not to be relied on: this call is deferred once more from within a deferred
# one, so that it runs after every call deferred meanwhile, DGX's among them.
function(_dgx_ui_pictures_finish)
    get_property(users GLOBAL PROPERTY DGX_UI_PICTURE_USERS)
    get_property(names GLOBAL PROPERTY DGX_UI_PICTURE_NAMES)
    if(NOT users OR NOT TARGET dgx_images_made) # no picture made of a file in this project: nothing to wait for
        return()
    endif()
    list(REMOVE_DUPLICATES users)
    foreach(lib IN LISTS users)
        foreach(rule dgx_images_made dgx_assets_made)
            if(TARGET ${rule})
                add_dependencies(${lib} ${rule})
            endif()
        endforeach()
    endforeach()
    set_property(DIRECTORY "${CMAKE_SOURCE_DIR}" APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${names})
endfunction()

# The files of texts, when every page is known; DGX's rule of the fonts waits for them, and, as above, is created in a
# call deferred. A file of texts is written only when it changes, so it is no output of its rule but a byproduct: make
# would run the rule at every build, and ninja make the fonts again at every edit of a page.
function(_dgx_ui_texts_finish)
    get_property(fonts GLOBAL PROPERTY DGX_UI_TEXTS_FONTS)
    if(NOT fonts)
        return()
    endif()
    list(REMOVE_DUPLICATES fonts)
    get_property(pages GLOBAL PROPERTY DGX_UI_TEXTS_PAGES)
    get_property(depends GLOBAL PROPERTY DGX_UI_TEXTS_DEPENDS)
    list(REMOVE_DUPLICATES depends)
    idf_build_get_property(python PYTHON)
    set(out "${CMAKE_BINARY_DIR}/dgx_ui_texts")
    set(tool "${DGX_UI_COMPONENT_DIR}/tools/dgx_ui_texts.py")
    # a page or an appearance more or less, by a configure, makes the files again: their list is a file they depend on
    set(list_file "${out}/pages.list")
    set(old "")
    if(EXISTS "${list_file}")
        file(READ "${list_file}" old)
    endif()
    if(NOT old STREQUAL "${pages}")
        file(WRITE "${list_file}" "${pages}")
    endif()
    get_property(icons GLOBAL PROPERTY DGX_UI_TEXTS_ICONS)
    set(stamps "")
    foreach(font IN LISTS fonts)
        set(only "")
        if(font IN_LIST icons)
            set(only "--icons")
        endif()
        add_custom_command(OUTPUT "${out}/${font}.stamp"
            BYPRODUCTS "${out}/${font}.txt"
            COMMAND ${python} "${tool}" "${font}" "${out}/${font}.txt" "${out}/${font}.stamp" ${only} ${pages}
            DEPENDS "${tool}" "${list_file}" ${depends}
            COMMENT "dgx-ui: the texts drawn in the font ${font}"
            VERBATIM)
        list(APPEND stamps "${out}/${font}.stamp")
    endforeach()
    add_custom_target(dgx_ui_texts_made DEPENDS ${stamps})
    foreach(rule dgx_fonts_made dgx_assets_made) # the second makes the fonts too, where they are embedded as files
        if(TARGET ${rule})
            add_dependencies(${rule} dgx_ui_texts_made)
        endif()
    endforeach()
endfunction()

function(_dgx_ui_after_all)
    cmake_language(DEFER CALL _dgx_ui_pictures_finish)
    cmake_language(DEFER CALL _dgx_ui_texts_finish)
endfunction()
cmake_language(DEFER CALL _dgx_ui_after_all)
