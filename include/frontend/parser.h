#ifndef _READ_H
#define _READ_H

#include "../../include/common/bin_tree.h"

struct var_s {
    char* name;
};

struct fun_s {
    char* name;
};

struct text_info_s {
    char*   string;
    ssize_t str_size;
    char*   cur_symbol;

    token_s** token_arr;
    ssize_t   count_tokens;
    token_s** cur_token;

    var_s* var_table;
    size_t var_table_size;
    size_t var_table_capacity;

    fun_s* fun_table;
    size_t fun_table_size;
    size_t fun_table_capacity;
};

node_s*      parser        (text_info_s* text_info);
error_code_e text_info_init(text_info_s* text_info);
ssize_t      read_to_buffer(const char* const file_name, char** buffer);
error_code_e syntax_error  (const char* const message);

bool is_str_equal(const char* const first_str, const char* const second_str);

#endif
