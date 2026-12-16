#include <assert.h>
#include <ctype.h>

#include "../../include/common/symbol_table.h"

keyword_names_s keyword_names[] = {
        {"if",     IF_T,    sizeof("if")     - 1},
        {"while",  WHILE_T, sizeof("while")  - 1},
        {"init",   INIT_T,  sizeof("init")   - 1},
        {"def",    DEF_T,   sizeof("def")    - 1},
        {"return", RET_T,   sizeof("return") - 1}
};

error_code_e var_table_add(var_s* table, size_t* size, size_t* capacity, const char* name, size_t addr) {
    assert(table    != NULL);
    assert(name     != NULL);
    assert(size     != NULL);
    assert(capacity != NULL);

    if (*size == *capacity) {

        var_s* new_table = (var_s*)realloc(table, *capacity * 2);

        if (new_table == NULL) {
            LOG_ERROR("cant realloc fun_table");
            return ALLOCATION_ERROR;
        }

        table    = new_table;
        *capacity *= 2;
    }

    table[*size].name = name;
    table[*size].addr = addr;
    *size += 1;

    return SUCCESS;
}


error_code_e fun_table_add(fun_s* table, size_t* size, size_t* capacity, const char* name) {
    assert(table    != NULL);
    assert(name     != NULL);
    assert(size     != NULL);
    assert(capacity != NULL);

    if (*size == *capacity) {
        fun_s* new_table = (fun_s*)realloc(table, *capacity * 2);

        if (new_table == NULL) {
            LOG_ERROR("cant realloc fun_table");
            return ALLOCATION_ERROR;
        }

        table    = new_table;
        *capacity *= 2;
    }

    table[*size].name = name;
    (*size)++;

    return SUCCESS;
}


var_s* find_var(var_s* table, size_t size, const char* name) {
    assert(table != NULL);
    assert(name  != NULL);

    for (size_t ind = 0; ind < size; ind++) {

        if (is_str_equal(table[ind].name, name)) {
            return &table[ind];
        }

    }

    return NULL;
}


fun_s* find_fun(text_info_s* text_info, char* name) {
    assert(text_info != NULL);
    assert(name      != NULL);

    for (size_t ind = 0; ind < text_info->fun_table_size; ind++) {

        if (is_str_equal(text_info->fun_table[ind].name, name)) {
            return &text_info->fun_table[ind];
        }
    }

    return NULL;
}


ssize_t find_keyword(const char* const name) {
    assert(name != NULL);

    for (size_t ind = 0; ind < sizeof(keyword_names) / sizeof(keyword_names[0]); ind++) {

        if (is_str_equal(name, keyword_names[ind].name)) {
            return ind;
        }
    }

    return -1;
}


bool is_str_equal(const char* const first_str, const char* const second_str) {
    assert(first_str  != NULL);
    assert(second_str != NULL);
    size_t ind = 0;

    for (; first_str[ind] != '\0' && second_str[ind] != '\0'; ind++) {

        if (first_str[ind] !=  second_str[ind]) {
            return false;
        }
    }

    if ( first_str[ind] != '\0' && !isspace(first_str[ind]))  return false;
    if (second_str[ind] != '\0' && !isspace(second_str[ind])) return false;

    return true;
}
