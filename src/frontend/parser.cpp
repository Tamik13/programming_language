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

#define CUR_TOKEN       (*text_info->cur_token)
#define CUR_TOKEN_ADDR  (text_info->cur_token)
#define CUR_TOKEN_IND   ((int)(text_info->cur_token - text_info->token_arr))
#define CHECK_TOK(TYPE) ((*text_info->cur_token)->type == TYPE)

node_s* get_function_list            (text_info_s* text_info);
node_s* get_function_definition      (text_info_s* text_info);
node_s* get_function_name            (text_info_s* text_info);
node_s* get_function_params          (text_info_s* text_info);
node_s* get_param                    (text_info_s* text_info);
node_s* get_statement_list           (text_info_s* text_info);
node_s* get_statement                (text_info_s* text_info);
node_s* get_std_fun_statement        (text_info_s* text_info);
node_s* get_expression_statement     (text_info_s* text_info);
node_s* get_declaration_statement    (text_info_s* text_info);
node_s* get_selection_statement      (text_info_s* text_info);
node_s* get_additive_statement       (text_info_s* text_info);
node_s* get_multiplicative_expression(text_info_s* text_info);
node_s* get_primary_expression       (text_info_s* text_info);
node_s* get_function_call_params     (text_info_s* text_info);
node_s* get_identify                 (text_info_s* text_info);
node_s* get_const                    (text_info_s* text_info);


node_s* parser(text_info_s* text_info) {
    return get_function_list(text_info);
}


error_code_e text_info_init(text_info_s* text_info, const char* const file_name) {
    assert(text_info != NULL);

    text_info->count_tokens   = 0;
    text_info->str_size       = 0;
    text_info->var_table_size = 0;

    text_info->str_size   = read_to_buffer(file_name, &text_info->string);
    text_info->cur_symbol = text_info->string;

    if (text_info->str_size == -1) {
        LOG_ERROR("cant read ./code.txt");
        return ERROR_DURING_READ;
    }

    text_info->token_arr = NULL;
    text_info->cur_token = NULL;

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


node_s* get_function_list(text_info_s* text_info) {
    assert(text_info != NULL);

    node_s* node = NULL;

    while (CHECK_TOK(DEF_T)) {
        node = new_node(TYPE_STATE, {}, node, get_function_definition(text_info));
    }

    return node;
}


node_s* get_function_definition(text_info_s* text_info) {
    assert(text_info != NULL);

    if (!CHECK_TOK(DEF_T)) {
        syntax_error(CUR_TOKEN, "expected def");
        return NULL;
    }
    CUR_TOKEN_ADDR++;

    node_s* name = get_function_name(text_info);

    if (!CHECK_TOK(LBRA_T)) {
        syntax_error(CUR_TOKEN, "expected {");
        return NULL;
    }
    CUR_TOKEN_ADDR++;

    node_s* body = get_statement_list(text_info);

    if (!CHECK_TOK(RBRA_T)) {
        syntax_error(CUR_TOKEN, "expected }");
        return NULL;
    }
    CUR_TOKEN_ADDR++;

    return new_node(TYPE_KEYWORD, {.keyword = DEF_K}, name, body);
}


node_s* get_function_name(text_info_s* text_info) {
    assert(text_info != NULL);

    if (!CHECK_TOK(IDENT_T)) {
        syntax_error(CUR_TOKEN, "expected identifier");
        return NULL;
    }

    const char* name = (*text_info->cur_token)->data.name;

    if (CUR_TOKEN_IND > 0 && (*(text_info->cur_token - 1))->type == DEF_T) {
        fun_table_add(&text_info->fun_table,            &text_info->fun_table_size,
                    &text_info->fun_table_capacity,    name);
    }

    CUR_TOKEN_ADDR++;
    node_s* params = get_function_params(text_info);
    node_s* node   = new_node(TYPE_FUN, {.name = name}, params, NULL);
    return node;
}


node_s* get_function_params(text_info_s* text_info) {
    assert(text_info != NULL);

    if (!CHECK_TOK(LPAR_T)) {
        syntax_error(CUR_TOKEN, "expected ( after fun def");
        return NULL;
    }
    CUR_TOKEN_ADDR++;

    node_s* param = NULL;

    if (CHECK_TOK(IDENT_T)) {
        param = get_param(text_info);
        node_s** last_param = &param;

        while (CHECK_TOK(COMMA_T)) {
            CUR_TOKEN_ADDR++;

            (*last_param)->left = get_param(text_info);
            last_param          = &(*last_param)->left;

        }
    }

    if (!CHECK_TOK(RPAR_T)) {
        syntax_error(CUR_TOKEN, "expected ) after fun def");
        return NULL;
    }
    CUR_TOKEN_ADDR++;

    return param;
}


node_s* get_param(text_info_s* text_info) {
    assert(text_info != NULL);

    var_table_add(&text_info->var_table, &text_info->var_table_size, &text_info->var_table_capacity, CUR_TOKEN->data.name);

    node_s* param = new_node(TYPE_PARAM, {.name = CUR_TOKEN->data.name}, NULL, NULL);
    CUR_TOKEN_ADDR++;

    return param;
}


node_s* get_statement_list(text_info_s* text_info) {
    node_s* first_state = new_node(TYPE_STATE, {}, get_statement(text_info), NULL);
    node_s** last_state = &first_state->right;

    while (!CHECK_TOK(RBRA_T) && !CHECK_TOK(EOF_T)) {
        *last_state = new_node(TYPE_STATE, {}, get_statement(text_info), NULL);
        last_state = &(*last_state)->right;
    }

    return first_state;
}


node_s* get_statement(text_info_s* text_info) {
    assert(text_info != NULL); // TODO verify

    if (CHECK_TOK(IF_T)) {
        return get_selection_statement(text_info);
    }

    if (CHECK_TOK(OUT_T) || CHECK_TOK(IN_T)) {
        return get_std_fun_statement(text_info);
    }

    if (CHECK_TOK(INIT_T)) {
        node_s* node = get_expression_statement(text_info);
        if ((*text_info->cur_token)->type != SEMICOL_T) syntax_error(CUR_TOKEN, "expected ;");

        CUR_TOKEN_ADDR++;

        return node;
    }

    if (CHECK_TOK(RET_T)) {
        CUR_TOKEN_ADDR++;
        return new_node(TYPE_KEYWORD, {.keyword = RET_K}, get_statement(text_info), NULL);
    }

    if ((*(text_info->cur_token + 1))->type == EQU_T) {
        return get_declaration_statement(text_info);
    }

    node_s* node = get_additive_statement(text_info);

    if (!CHECK_TOK(SEMICOL_T)) {
        syntax_error(CUR_TOKEN, "expected ;");
    }

    CUR_TOKEN_ADDR++;

    LOG_OK("");
    return node;
}


node_s* get_std_fun_statement(text_info_s* text_info) {
    assert(text_info != NULL);

    if (CHECK_TOK(OUT_T)) {
        CUR_TOKEN_ADDR++;
        node_s* node = new_node(TYPE_KEYWORD, {.keyword = OUT_K}, get_identify(text_info), NULL);

        if (!CHECK_TOK(SEMICOL_T)) syntax_error(CUR_TOKEN, "expected ;");

        CUR_TOKEN_ADDR++;

        return node;
    }

    if (CHECK_TOK(IN_T)) {
        CUR_TOKEN_ADDR++;
        node_s* node = new_node(TYPE_KEYWORD, {.keyword = IN_K}, get_additive_statement(text_info), NULL);

        if (!CHECK_TOK(SEMICOL_T)) syntax_error(CUR_TOKEN, "expected ;");

        CUR_TOKEN_ADDR++;

        return node;
    }

    syntax_error(CUR_TOKEN, "expected std fun");
    return NULL;
}


node_s* get_expression_statement(text_info_s* text_info) {
    assert(text_info != NULL);

    if (CHECK_TOK(INIT_T)) {
        CUR_TOKEN_ADDR++;

        node_s* node = new_node(TYPE_KEYWORD, {.keyword = INIT_K}, get_identify(text_info), NULL);
        return node;
    }

    syntax_error(CUR_TOKEN, "expected expression");
    return NULL;
}


node_s* get_declaration_statement(text_info_s* text_info) {
    assert(text_info != NULL);

    node_s* lhs = get_identify(text_info);

    if (!CHECK_TOK(EQU_T)) {
        syntax_error(CUR_TOKEN, "expected =");
        return NULL;
    }
    CUR_TOKEN_ADDR++;
    node_s* rhs = get_statement(text_info);

    return new_node(TYPE_OP, {.op = OP_EQU}, lhs, rhs);
}


node_s* get_selection_statement(text_info_s* text_info) {
    assert(text_info != NULL); // TODO verify


    if (CHECK_TOK(IF_T)) {
        node_s* condition = NULL;
        node_s* body      = NULL;

        CUR_TOKEN_ADDR++;

        if (!CHECK_TOK(LPAR_T)) syntax_error(CUR_TOKEN, "expected '(' after if");
        CUR_TOKEN_ADDR++;

        condition = get_additive_statement(text_info);

        if (!CHECK_TOK(RPAR_T)) syntax_error(CUR_TOKEN, "expected ')' after if");
        CUR_TOKEN_ADDR++;

        if (!CHECK_TOK(LBRA_T)) syntax_error(CUR_TOKEN, "expected '{' after if");
        CUR_TOKEN_ADDR++;

        body = get_statement_list(text_info);

        if (!CHECK_TOK(RBRA_T)) syntax_error(CUR_TOKEN, "expected '}' after if");
        CUR_TOKEN_ADDR++;

        return new_node(TYPE_KEYWORD, {.keyword = IF_K}, condition, body);
    }

    syntax_error(CUR_TOKEN, "expected selection statement");
    return NULL;
}


node_s* get_additive_statement(text_info_s* text_info) {
    assert(text_info != NULL); // TODO verify

    node_s* val = get_multiplicative_expression(text_info);

    while (CUR_TOKEN->type == PL_T || CUR_TOKEN->type == MIN_T) {

        if (CUR_TOKEN->type == PL_T) {
            CUR_TOKEN_ADDR++;
            val = op_pl(val, get_multiplicative_expression(text_info));

        } else {
            CUR_TOKEN_ADDR++;
            val = op_min(val, get_multiplicative_expression(text_info));
        }
    }

    LOG_OK("");
    return val;
}


node_s* get_multiplicative_expression(text_info_s* text_info) {
    assert(text_info != NULL); // TODO verify

    node_s* val = get_primary_expression(text_info);

    while (CHECK_TOK(MUL_T) || CHECK_TOK(DIV_T)) {

        if (CHECK_TOK(MUL_T)) {
            CUR_TOKEN_ADDR++;
            val = op_mul(val, get_primary_expression(text_info));

        } else {
            CUR_TOKEN_ADDR++;
            val = op_div(val, get_primary_expression(text_info));
        }
    }

    LOG_OK("");
    return val;
}


node_s* get_primary_expression(text_info_s* text_info) {
    assert(text_info != NULL); // TODO verify

    if (CHECK_TOK(LPAR_T)) {
        CUR_TOKEN_ADDR++;
        node_s* val = get_additive_statement(text_info);

        if (!CHECK_TOK(RPAR_T)) {
            syntax_error(CUR_TOKEN, "expected )");
        }

        CUR_TOKEN_ADDR++;
        LOG_OK("");
        return val;

    } else {
        switch (CUR_TOKEN->type) {

            case IDENT_T:
                return get_identify(text_info);

            case CONST_T:
                return get_const(text_info);

            default:
                LOG_ERROR("incorrect switch");
                syntax_error(CUR_TOKEN, "expected primary expression");
                return NULL;
        }
    }
}


node_s* get_function_call_params(text_info_s* text_info) {
    assert(text_info != NULL);

    if (!CHECK_TOK(LPAR_T)) {
        syntax_error(CUR_TOKEN, "expected ( after fun call");
        return NULL;
    }
    CUR_TOKEN_ADDR++;

    node_s*  first = NULL;
    node_s** last  = &first;

    if (!CHECK_TOK(RPAR_T)) {
        while (true) {
            node_s* arg = get_additive_statement(text_info);
            *last = new_node(TYPE_STATE, {}, arg, NULL);
            last  = &(*last)->right;

            if (!CHECK_TOK(COMMA_T)) break;
            CUR_TOKEN_ADDR++;
        }
    }

    if (!CHECK_TOK(RPAR_T)) {
        syntax_error(CUR_TOKEN, "expected ) after fun call");
        return NULL;
    }
    CUR_TOKEN_ADDR++;

    return first;
}


node_s* get_identify(text_info_s* text_info) {
    assert(text_info != NULL); // TODO verify

    if (!CHECK_TOK(IDENT_T)) {
        syntax_error(CUR_TOKEN, "expected identifier");
        return NULL;
    }

    const char* name = CUR_TOKEN->data.name;

    if (CUR_TOKEN_IND > 0 && (*(CUR_TOKEN_ADDR - 1))->type == INIT_T) {

        var_table_add(&text_info->var_table,            &text_info->var_table_size,
                      &text_info->var_table_capacity,   name); // TODO var_addr

        node_s* node = var_node(name);
        CUR_TOKEN_ADDR++;
        return node;
    }

    var_s* var = find_var(text_info->var_table, text_info->var_table_size, name);

    if (var != NULL) {
        CUR_TOKEN_ADDR++;
        return var_node(var->name);
    }

    fun_s* fun = find_fun(text_info->fun_table, text_info->fun_table_size, name);

    if (fun == NULL) {
        syntax_error(CUR_TOKEN, "undeclared fun");
        return NULL;
    }

    CUR_TOKEN_ADDR++;
    node_s* params = get_function_call_params(text_info);
    node_s* node   = new_node(TYPE_FUN, {.name = name}, params, NULL);
    return node;
}


node_s* get_const(text_info_s* text_info) {
    assert(text_info != NULL); // TODO verify

    token_s* token = *text_info->cur_token;
    CUR_TOKEN_ADDR++;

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
    if (*buffer == NULL) {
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

    if (count_read <= 0 || (size_t)count_read > size) {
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


error_code_e syntax_error(token_s* cur_token, const char* const message) {
    fprintf(stderr, COLOR_TEXT("syntax error: %s\n", RED_D), message); // TODO more info
    fprintf(stderr, COLOR_TEXT("cur_token: %s\n", RED_D), token_to_str(cur_token));

    exit(SYNTAX_ERROR); // TODO del exit

    return SYNTAX_ERROR;
}


size_t read_name(char* string, char* name_buffer, size_t ind, size_t size) {
    assert(string != NULL);
    size_t name_end = ind;

    while (name_end < size && (isalpha(string[name_end]) || string[name_end] == '_' || isdigit(string[name_end]))) {
        name_buffer[name_end - ind] = string[name_end];
        name_end++;
    }

    return name_end - ind;
}

#undef CUR_SYMBOL_ADDR
#undef CUR_TOKEN_ADDR
