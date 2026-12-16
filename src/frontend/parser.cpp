#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <math.h>
#include <unistd.h>
#include <fcntl.h>
#include <ctype.h>

#include "../../include/common/bin_tree.h"
#include "../../include/common/create_node.h"
#include "../../include/frontend/write.h"
#include "../../include/frontend/parser.h"

#define CUR_TOKEN        *text_info->cur_token // TODO DSL
#define CUR_TOKEN_ADDR    text_info->cur_token

node_s* get_statement_list           (text_info_s* text_info);
node_s* get_statement                (text_info_s* text_info);
node_s* get_expression_statement     (text_info_s* text_info);
node_s* get_declaration_statement    (text_info_s* text_info);
node_s* get_selection_statement      (text_info_s* text_info);
node_s* get_additive_statement       (text_info_s* text_info);
node_s* get_multiplicative_expression(text_info_s* text_info);
node_s* get_primary_expression       (text_info_s* text_info);
node_s* get_identifier               (text_info_s* text_info);
node_s* get_const                    (text_info_s* text_info);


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

    text_info->var_table_capacity = 2;
    text_info->var_table_size     = 0;

    text_info->var_table = (var_s*)calloc(text_info->var_table_capacity, sizeof(var_s));

    if (text_info->var_table == NULL) {
        LOG_ERROR("cant calloc car_table");
        return ALLOCATION_ERROR;
    }

    text_info->fun_table_capacity = 2;
    text_info->fun_table_size     = 0;

    text_info->fun_table = (fun_s*)calloc(text_info->fun_table_capacity, sizeof(fun_s));

    if (text_info->fun_table == NULL) {
        free(text_info->var_table);
        LOG_ERROR("cant calloc car_table");
        return ALLOCATION_ERROR;
    }


    return SUCCESS;
}


error_code_e tables_init(tables_s* table) {
    table->var_table_capacity = 2;
    table->var_table_size     = 0;

    table->var_table = (var_s*)calloc(table->var_table_capacity, sizeof(var_s));

    if (table->var_table == NULL) {
        LOG_ERROR("cant calloc car_table");
        return ALLOCATION_ERROR;
    }

    table->fun_table_capacity = 2;
    table->fun_table_size     = 0;

    table->fun_table = (fun_s*)calloc(table->fun_table_capacity, sizeof(fun_s));

    if (table->fun_table == NULL) {
        free(table->var_table);
        LOG_ERROR("cant calloc car_table");
        return ALLOCATION_ERROR;
    }

    return SUCCESS;
}


node_s* get_statement_list(text_info_s* text_info) {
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

    if ((*(text_info->cur_token + 1))->type == EQU_T) {
        return get_declaration_statement(text_info);
    }

    node_s* node = get_additive_statement(text_info);

    if ((*text_info->cur_token)->type != SEMICOL_T) {
        syntax_error("expected ;");
    }

    text_info->cur_token++;

    LOG_OK("");
    return node;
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


node_s* get_declaration_statement(text_info_s* text_info) {
    assert(text_info != NULL);

    node_s* lhs = get_identifier(text_info);

    if ((*text_info->cur_token)->type != EQU_T) {
        syntax_error("expected =");
        return NULL;
    }
    text_info->cur_token++;
    node_s* rhs = get_statement(text_info);

    return new_node(TYPE_OP, {.op = OP_EQU}, lhs, rhs);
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

    while ((*text_info->cur_token)->type == MUL_T || (*text_info->cur_token)->type == DIV_T) {

        if ((*text_info->cur_token)->type == MUL_T) {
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

        var_table_add(text_info->var_table,            &text_info->var_table_size,
                      &text_info->var_table_capacity, (*text_info->cur_token)->data.name, 0); // TODO var_addr

        node_s* node = var_node((*text_info->cur_token)->data.name);
        text_info->cur_token++;
        return node;
    }

    var_s* var = find_var(text_info->var_table, text_info->var_table_size, (*text_info->cur_token)->data.name);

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

#undef CUR_SYMBOL_ADDR
#undef CUR_TOKEN_ADDR
