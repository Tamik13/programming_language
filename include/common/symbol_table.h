#ifndef _SYMBOL_TABLE_H
#define _SYMBOL_TABLE_H

#include "../../include/common/bin_tree.h"

struct var_s {
    const char* name;
    size_t      addr;
};

struct fun_s {
    const char* name;
};

struct text_info_s {
    char*   string;
    ssize_t str_size;
    char*   cur_symbol;

    size_t cur_line;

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

struct tables_s {
    var_s* var_table;
    size_t var_table_size;
    size_t var_table_capacity;

    fun_s* fun_table;
    size_t fun_table_size;
    size_t fun_table_capacity;
};

struct keyword_names_s {
        const char* const name_in_code;
        const char* const name_in_tree;
        token_type_e      keyword;
        size_t            len;
};

extern keyword_names_s keyword_names[];

error_code_e tables_init(tables_s* table);

error_code_e var_table_add(var_s** table, size_t* size, size_t* capacity, const char* name);
error_code_e fun_table_add(fun_s** table, size_t* size, size_t* capacity, const char* name);

var_s* find_var(var_s* table, size_t size, const char* name);
fun_s* find_fun(fun_s* table, size_t size, const char* name);

ssize_t find_keyword(const char* const name);
bool    is_str_equal(const char* const first_str, const char* const second_str);

#endif
