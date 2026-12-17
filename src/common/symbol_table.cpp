#include <assert.h>
#include <ctype.h>
#include <wchar.h>
#include <clocale>

#include "../../include/common/symbol_table.h"

bool isalpha_rus(wchar_t c);

keyword_names_s keyword_names[] = {
        {"if",     "если хранить девственность до",   IF_T,    sizeof("если хранить девственность до")     - 1}, // если хранить девственность до
        {"while",  "while",                           WHILE_T, sizeof("while")  - 1},                            //
        {"init",   "я переродился в другом мире как", INIT_T,  sizeof("я переродился в другом мире как")   - 1}, // я переродился в другом мире как
        {"def",    "квест",                           DEF_T,   sizeof("квест")    - 1},                          // квест
        {"return", "поднятие уровня",                 RET_T,   sizeof("поднятие уровня") - 1},                   // поднятие уровня
        {"print",  "экранизация",                     OUT_T,   sizeof("экранизация")   - 1},                     // экранизация
        {"input",  "читай ранобэ",                    IN_T,    sizeof("читай ранобэ")  - 1}                      // читай ранобэ
};

error_code_e var_table_add(var_s** table, size_t* size, size_t* capacity, const char* name) {
    assert(table    != NULL);
    assert(name     != NULL);
    assert(size     != NULL);
    assert(capacity != NULL);

    static size_t addr = 0;

    if (*size == *capacity) {

        var_s* new_table = (var_s*)realloc(*table, *capacity * 2 * sizeof(var_s));

        if (new_table == NULL) {
            LOG_ERROR("cant realloc fun_table");
            return ALLOCATION_ERROR;
        }

        *table    = new_table;
        *capacity *= 2;
    }

    (*table)[*size].name = name;
    (*table)[*size].addr = addr++;
    *size += 1;

    return SUCCESS;
}


error_code_e fun_table_add(fun_s** table, size_t* size, size_t* capacity, const char* name) {
    assert(table    != NULL);
    assert(name     != NULL);
    assert(size     != NULL);
    assert(capacity != NULL);

    if (*size == *capacity) {
        fun_s* new_table = (fun_s*)realloc(*table, *capacity * 2 * sizeof(fun_s));

        if (new_table == NULL) {
            LOG_ERROR("cant realloc fun_table");
            return ALLOCATION_ERROR;
        }

        *table    = new_table;
        *capacity *= 2;
    }

    (*table)[*size].name = name;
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


fun_s* find_fun(fun_s* table, size_t size, const char* name) {
    assert(table != NULL);
    assert(name  != NULL);

    for (size_t ind = 0; ind < size; ind++) {

        if (is_str_equal(table[ind].name, name)) {
            return &table[ind];
        }
    }

    return NULL;
}


ssize_t find_keyword(const char* const name) {
    assert(name != NULL);

    for (size_t ind = 0; ind < sizeof(keyword_names) / sizeof(keyword_names[0]); ind++) {

        if (is_str_equal(name, keyword_names[ind].name_in_tree) || is_str_equal(name, keyword_names[ind].name_in_code)) {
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

    if (isalpha(first_str[ind])  || first_str[ind] ==  '_' || isdigit(first_str[ind]))  return false;
    if (isalpha(second_str[ind]) || second_str[ind] == '_' || isdigit(second_str[ind])) return false;

    return true;
}
