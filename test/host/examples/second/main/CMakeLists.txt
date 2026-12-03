idf_component_register(SRCS "main.c")
dgx_ui_appearance(second_look.json)
dgx_ui_tree(second.json APPEARANCE second_look.json)
dgx_fonts_files()
