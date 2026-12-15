#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <math.h>
#include <unistd.h>
#include <fcntl.h>
#include <ctype.h>

#include "../../include/common/bin_tree.h"
#include "../../include/common/create_node.h"
#include "../../include/frontend/parser.h"
#include "../../include/frontend/write.h"

#define CUR_TOKEN        *text_info->cur_token // TODO DSL
#define CUR_TOKEN_ADDR    text_info->cur_token

node_s* get_statement_list           (text_info_s* text_info);
node_s* get_statement                (text_info_s* text_info);
node_s* get_expression_statement     (text_info_s* text_info);
node_s* get_selection_statement      (text_info_s* text_info);
node_s* get_additive_statement       (text_info_s* text_info);
node_s* get_multiplicative_expression(text_info_s* text_info);
node_s* get_primary_expression       (text_info_s* text_info);
node_s* get_identifier               (text_info_s* text_info);
node_s* get_const                    (text_info_s* text_info);

error_code_e var_table_add(text_info_s* text_info, char* name);
error_code_e fun_table_add(text_info_s* text_info, char* name);

var_s* find_var(text_info_s* text_info, char* name);
fun_s* find_fun(text_info_s* text_info, char* name);


node_s* parser(text_info_s* text_info) {
    return get_statement_list(text_info);
}


error_code_e text_info_init(text_info_s* text_info) {
    assert(text_info != NULL);

    text_info->count_tokens   = 0;
    text_info->str_size       = 0;
    text_info->var_table_size = 0;

    text_info->string    = NULL;
    text_info->token_arr = NULL;

    text_info->cur_token  = NULL;
    text_info->cur_symbol = NULL;

    text_info->var_table_capacity = 2;

    text_info->var_table = (var_s*)calloc(text_info->var_table_capacity, sizeof(var_s));

    return SUCCESS;
}


node_s* get_statement_list(text_info_s* text_info) {
    token_arr_dmp(text_info);
    node_s* first_state = new_node(TYPE_STATE, {}, get_statement(text_info), NULL);
    node_s** last_state = &first_state->right;

    while ((*text_info->cur_token)->type != RBRA_T && (*text_info->cur_token)->type != EOF_T) {
        *last_state = new_node(TYPE_STATE, {}, get_statement(text_info), NULL);
        last_state = &(*last_state)->right;
    }

    return first_state;
}


node_s* get_statement(text_info_s* text_info) {
    assert(text_info != NULL); // TODO verify

    if ((*text_info->cur_token)->type == IF_T) {
        return get_selection_statement(text_info);
    }

    if ((*text_info->cur_token)->type == INIT_T) {
        node_s* node = get_expression_statement(text_info);
        if ((*text_info->cur_token)->type != SEMICOL_T) syntax_error("expected ;");

        text_info->cur_token++;

        return node;
    }

    node_s* val = get_additive_statement(text_info);

    if ((*text_info->cur_token)->type != SEMICOL_T) {
        syntax_error("expected ;");
    }

    text_info->cur_token++;

    LOG_OK("");
    return val;
}


node_s* get_expression_statement(text_info_s* text_info) {
    assert(text_info != NULL);

    if ((*text_info->cur_token)->type == INIT_T) {
        text_info->cur_token++;

        node_s* node = new_node(TYPE_KEYWORD, {.keyword = INIT_K}, get_identifier(text_info), NULL);
        return node;
    }

    syntax_error("expected expression");
    return NULL;
}


node_s* get_selection_statement(text_info_s* text_info) {
    assert(text_info != NULL); // TODO verify


    if ((*text_info->cur_token)->type == IF_T) {
        node_s* condition = NULL;
        node_s* body      = NULL;

        text_info->cur_token++;

        if ((*text_info->cur_token)->type != LPAR_T) syntax_error("expected '(' after if");
        text_info->cur_token++;

        condition = get_additive_statement(text_info);

        if ((*text_info->cur_token)->type != RPAR_T) syntax_error("expected ')' after if");
        text_info->cur_token++;

        body = get_statement(text_info);

        return new_node(TYPE_KEYWORD, {.keyword = IF_K}, condition, body);
    }

    syntax_error("expected selection statement");
    return NULL;
}


node_s* get_additive_statement(text_info_s* text_info) {
    assert(text_info != NULL); // TODO verify

    node_s* val = get_multiplicative_expression(text_info);
    token_s* token = *text_info->cur_token;

    while (token->type == PL_T || token->type == MIN_T) {

        if (token->type == PL_T) {
            text_info->cur_token++;
            val = op_pl(val, get_multiplicative_expression(text_info));

        } else {
            text_info->cur_token++;
            val = op_min(val, get_multiplicative_expression(text_info));
        }

        token = *text_info->cur_token;
    }

    LOG_OK("");
    return val;
}


node_s* get_multiplicative_expression(text_info_s* text_info) {
    assert(text_info != NULL); // TODO verify

    node_s* val    = get_primary_expression(text_info);
    token_s* token = *text_info->cur_token;

    while (token->type == MUL_T || token->type == DIV_T) {

        if (token->type == MUL_T) {
            text_info->cur_token++;
            val = op_mul(val, get_primary_expression(text_info));

        } else {
            text_info->cur_token++;
            val = op_div(val, get_primary_expression(text_info));
        }
    }

    LOG_OK("");
    return val;
}


node_s* get_primary_expression(text_info_s* text_info) {
    assert(text_info != NULL); // TODO verify

    token_s* token = *text_info->cur_token;

    if (token->type == LPAR_T) {
        text_info->cur_token++;
        node_s* val = get_additive_statement(text_info);

        if (token->type != RPAR_T) {
            syntax_error("expected )");
        }

        text_info->cur_token++;
        LOG_OK("");
        return val;

    } else {
        switch (token->type) {

            case IDENT_T:
                return get_identifier(text_info);

            case CONST_T:
                return get_const(text_info);

            default:
                LOG_ERROR("incorrect switch");
                syntax_error("expected primary expression");
                return NULL;
        }
    }
}


node_s* get_identifier(text_info_s* text_info) {
    assert(text_info != NULL); // TODO verify

    if ((*text_info->cur_token)->type != IDENT_T) {
        syntax_error("expected identifier");
        return NULL;
    }

    if ((int)(text_info->cur_token - text_info->token_arr) > 0 && (*(text_info->cur_token - 1))->type == INIT_T) {
        var_table_add(text_info, (*text_info->cur_token)->data.name);
        node_s* node = var_node((*text_info->cur_token)->data.name);
        text_info->cur_token++;
        return node;
    }

    var_s* var = find_var(text_info, (*text_info->cur_token)->data.name);

    if (var == NULL) {
        syntax_error("undeclared identifier");
        return NULL;
    }

    text_info->cur_token++;
    return var_node(var->name);
}


node_s* get_const(text_info_s* text_info) {
    assert(text_info != NULL); // TODO verify

    token_s* token = *text_info->cur_token;
    text_info->cur_token++;

    LOG_OK("");
    return const_node(token->data.value);
}


error_code_e var_table_add(text_info_s* text_info, char* name) {
    assert(text_info != NULL);
    assert(name      != NULL);

    if (text_info->var_table_size == text_info->var_table_capacity) {
        var_s* new_var_table = (var_s*)realloc(text_info->var_table, text_info->var_table_capacity * 2);

        if (new_var_table == NULL) {
            LOG_ERROR("cant realloc var_table");
            return ALLOCATION_ERROR;
        }

        text_info->var_table          = new_var_table;
        text_info->var_table_capacity *= 2;
    }

    text_info->var_table[text_info->var_table_size].name = name;
    text_info->var_table_size++;

    return SUCCESS;
}


error_code_e fun_table_add(text_info_s* text_info, char* name) {
    assert(text_info != NULL);
    assert(name      != NULL);

    if (text_info->fun_table_size == text_info->fun_table_capacity) {
        fun_s* new_fun_table = (fun_s*)realloc(text_info->fun_table, text_info->fun_table_capacity * 2);

        if (new_fun_table == NULL) {
            LOG_ERROR("cant realloc fun_table");
            return ALLOCATION_ERROR;
        }

        text_info->fun_table          = new_fun_table;
        text_info->fun_table_capacity *= 2;
    }

    text_info->fun_table[text_info->fun_table_size].name = name;
    text_info->fun_table_size++;

    return SUCCESS;
}


var_s* find_var(text_info_s* text_info, char* name) {
    assert(text_info != NULL);
    assert(name      != NULL);

    for (size_t ind = 0; ind < text_info->var_table_size; ind++) {

        if (is_str_equal(text_info->var_table[ind].name, name)) {
            return &text_info->var_table[ind];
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


ssize_t read_to_buffer(const char* const file_name, char** buffer) {
    assert(file_name != NULL);

    size_t  size = 0;
    ssize_t count_read = -1;
    if (stat_get_size(file_name, &size) != SUCCESS) {
        LOG_ERROR("incorrect file name");
        return -1;
    }

    *buffer = (char*)calloc(size, sizeof(char));
    if (buffer == NULL) {
        LOG_ERROR("error during buffer allocation");
        return ALLOCATION_ERROR;
    }

    int file = open(file_name, O_RDONLY);

    if (file == -1) {
        free(*buffer);
        LOG_ERROR("cant open data_base");
        return -1;
    }

    if ((count_read = read(file, *buffer, size - 1)) == -1) {
        LOG_ERROR("cant read data_base");
        return -1;
    }

    if (count_read <= 0 && (size_t)count_read > size) {
        LOG_ERROR("count_read > size or count_read <= 0");
        close(file);
        return -1;
    }

    if (close(file) == -1) {
        LOG_ERROR("error during close data_base");
    }

    LOG_OK("");
    return count_read;
}


error_code_e syntax_error(const char* const message) {
    fprintf(stderr, COLOR_TEXT("syntax error: %s\n", RED_D), message); // TODO more info

    exit(SYNTAX_ERROR); // TODO del exit

    return SYNTAX_ERROR;
}


size_t read_name(char* string, char* name_buffer, size_t ind, size_t size) {
    assert(string != NULL);
    size_t name_end = ind;

    while (name_end < size && (isalpha(string[name_end]) || string[name_end] == '_')) {
        name_buffer[name_end - ind] = string[name_end];
        name_end++;
    }

    return name_end - ind;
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

    if ( first_str[ind] != '\0' &&  !isspace(first_str[ind])) return false;
    if (second_str[ind] != '\0' && !isspace(second_str[ind])) return false;

    return true;
}

#undef CUR_SYMBOL_ADDR
#undef CUR_TOKEN_ADDR
