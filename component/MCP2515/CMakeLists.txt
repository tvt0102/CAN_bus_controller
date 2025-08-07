set(app_src mcp2515.c process_data.c)
set(pre_req log esp_timer driver)
idf_component_register(SRCS ${app_src}
                    INCLUDE_DIRS "."
                    REQUIRES ${pre_req})