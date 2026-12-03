idf_component_register(SRCS "main.c" INCLUDE_DIRS "." REQUIRES dgx-ui second third)
# where the program reads a.json at run time, to load it beside the tree made of it
target_compile_definitions(${COMPONENT_LIB} PRIVATE PAGES_DIR="${CMAKE_CURRENT_LIST_DIR}/pages")

dgx_ui_names(vocab.txt HEADERS headers/program.h)                            # vocab.c, vocab.h: vocab_names
dgx_ui_tree(pages/a.json NAMES vocab.txt HEADERS headers/program.h)           # a.c, a.h: the tree's name inside, sound_add()
dgx_ui_tree(b.json PREFIX other NAMES vocab.txt HEADERS headers/program.h)    # other.c, other.h: other_add()
# on the second component's appearance: a tree, and the tables a page of it is loaded on
dgx_ui_tree(framed.json NAMES vocab.txt APPEARANCE ../components/second/look.json HEADERS headers/program.h)   # framed.c, framed.h: framed_add()
dgx_ui_names(vocab.txt PREFIX themed APPEARANCE ../components/second/look.json HEADERS headers/program.h)        # themed.c, themed.h: themed_names
# a picture of a file: DGX makes art/logo.png a file of bytes by images.txt and embeds it; the page names it @logo,
# of 1 bit, which needs no virtual screens of DGX
dgx_image_needs_file(images.txt)
dgx_ui_tree(pictured.json NAMES pictures.txt APPEARANCE ../components/second/look.json)                          # pictured.c, pictured.h
# the texts of the pages drawn in a font, a file DGX's need may take; the pages of every component are in it
dgx_ui_texts(note_texts note)
# a source of the program joined by a line, as the builder appends it, where SRCS is not edited
dgx_ui_program(joined.c)

# the cases test_hook.py configures, each refused
if(HOOK_CASE STREQUAL "files_twice")
    dgx_ui_tree(more/a.json NAMES vocab.txt HEADERS headers/program.h)
elseif(HOOK_CASE STREQUAL "prefix_not_c")
    dgx_ui_tree(b.json PREFIX 1x NAMES vocab.txt)
elseif(HOOK_CASE STREQUAL "prefix_dgx")
    dgx_ui_tree(b.json PREFIX dgx_x NAMES vocab.txt)
elseif(HOOK_CASE STREQUAL "names_not_c")
    dgx_ui_names(my-vocab.txt)
elseif(HOOK_CASE STREQUAL "file_no_name")
    dgx_ui_tree("odd page.json" NAMES vocab.txt)
elseif(HOOK_CASE STREQUAL "file_dash")
    dgx_ui_tree(-page.json NAMES vocab.txt)
elseif(HOOK_CASE STREQUAL "word")
    dgx_ui_tree(b.json PREFX other2)
elseif(HOOK_CASE STREQUAL "appearance_unmade")
    dgx_ui_tree(framed.json PREFIX framed2 NAMES vocab.txt APPEARANCE ../components/third/d.json)
elseif(HOOK_CASE STREQUAL "texts_font")
    dgx_ui_texts(note_texts 1note)
elseif(HOOK_CASE STREQUAL "program_missing")
    dgx_ui_program(missing.c)
elseif(HOOK_CASE STREQUAL "refused")
    dgx_ui_tree(bad.json PREFIX bad NAMES vocab.txt)
endif()
