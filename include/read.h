#ifndef _READ_H
#define _READ_H

#include "../include/bin_tree.h"

struct var_s {
    char* name;
    double value;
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
};

ssize_t read_to_buffer(const char* const file_name, char** buffer);

#endif
