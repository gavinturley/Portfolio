idf_component_register(SRCS main.c game.c player.c com.c
                       INCLUDE_DIRS .
                       PRIV_REQUIRES esp_timer config lcd pin joy net)
# PRIV_REQUIRES ...
# target_compile_options(${COMPONENT_LIB} PRIVATE "-Wno-format")
