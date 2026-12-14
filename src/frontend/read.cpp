#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <math.h>
#include <unistd.h>
#include <fcntl.h>

#include "../../include/bin_tree.h"
#include "../../include/create_node.h"
#include "../../include/read.h"
#include "../../include/write.h"

ssize_t lexical_analysis(text_info_s* text_info);

token_s* lex_num     (text_info_s* text_info);
token_s* lex_keywords(text_info_s* text_info);

node_s* get_statement_list           (text_info_s* text_info);
node_s* get_statement                (text_info_s* text_info);
node_s* get_selection_statement      (text_info_s* text_info);
node_s* get_additive_statement       (text_info_s* text_info);
node_s* get_multiplicative_expression(text_info_s* text_info);
node_s* get_primary_expression       (text_info_s* text_info);
node_s* get_identifier               (text_info_s* text_info);
node_s* get_const                    (text_info_s* text_info);

error_code_e syntax_error(const char* const message);

int main() { // TODO remove main
    SAFE_CALL( log_start(), )

    text_info_s text_info = {};

    text_info.str_size   = read_to_buffer("./code.txt", &text_info.string);
    text_info.cur_symbol = text_info.string;

    if (text_info.str_size == -1) {
        LOG_ERROR("cant read ./code.txt");
        return ERROR_DURING_READ;
    }

    lexical_analysis(&text_info);
    text_info.cur_token = text_info.token_arr;

    bin_tree_s op_tree  = {};
    op_tree.root        = get_statement_list(&text_info);
    op_tree.count_nodes = count_nodes(op_tree.root);

    bin_tree_dmp(&op_tree);

    free(text_info.string);
    free(text_info.token_arr);
    SAFE_CALL( log_end(), )
    return 0;
}


ssize_t lexical_analysis(text_info_s* text_info) {
    assert(text_info != NULL); // TODO verify

    text_info->token_arr = (token_s**)calloc(text_info->str_size, sizeof(token_s*));
    text_info->count_tokens = 0;

    if (text_info->token_arr == NULL) {
        LOG_ERROR("error during calloc op_arr");
        return -1;
    }

    while ((size_t)(text_info->cur_symbol - text_info->string) < text_info->str_size) {

        switch (*text_info->cur_symbol) {
            case ' ':  case '\n': case '\t':
            case '\r': case '\v': case '\f':
                text_info->cur_symbol++;
                break;

            case '+': (text_info->token_arr)[text_info->count_tokens++] = new_token(PL_T,  {.value = NAN}); text_info->cur_symbol++; break;
            case '-': (text_info->token_arr)[text_info->count_tokens++] = new_token(MIN_T, {.value = NAN}); text_info->cur_symbol++; break;
            case '*': (text_info->token_arr)[text_info->count_tokens++] = new_token(MUL_T, {.value = NAN}); text_info->cur_symbol++; break;
            case '/': (text_info->token_arr)[text_info->count_tokens++] = new_token(DIV_T, {.value = NAN}); text_info->cur_symbol++; break;
            // TODO сократить
            case '(': (text_info->token_arr)[text_info->count_tokens++] = new_token(LPAR_T, {.value = NAN}); text_info->cur_symbol++; break;
            case ')': (text_info->token_arr)[text_info->count_tokens++] = new_token(RPAR_T, {.value = NAN}); text_info->cur_symbol++; break;

            case ';': (text_info->token_arr)[text_info->count_tokens++] = new_token(SEMICOL_T, {.value = NAN}); text_info->cur_symbol++; break;

            case '0': case '1': case '2': case '3': case '4':
            case '5': case '6': case '7': case '8': case '9':
                (text_info->token_arr)[text_info->count_tokens++] = lex_num(text_info);
                break;

            default:
                (text_info->token_arr)[text_info->count_tokens] = lex_keywords(text_info);

                if ((text_info->token_arr)[text_info->count_tokens] == NULL) return syntax_error("incorrect symbol");
                text_info->count_tokens++;
        }
    }

    (text_info->token_arr)[text_info->count_tokens++] = new_token(EOF_T, {.value = NAN});

    return text_info->count_tokens;
}


token_s* lex_num(text_info_s* text_info) {
    assert(text_info != NULL); // TODO verify

    char*  end_num = NULL;
    double val     = strtod(text_info->cur_symbol, &end_num);

    if (end_num == text_info->cur_symbol) {
        LOG_ERROR("not a num");
        return NULL;
    }

    text_info->cur_symbol = end_num;

    return new_token(CONST_T, {.value = val});
}


token_s* lex_keywords(text_info_s* text_info) {
    assert(text_info != NULL);

    int is_if = strncmp(text_info->cur_symbol, "if", sizeof("if") - 1);

    if (is_if == 0) {
        text_info->cur_symbol += 2;
        return new_token(IF_T, {.value = NAN});
    }

    return NULL;
}


node_s* get_statement_list(text_info_s* text_info) {
    token_arr_dmp(text_info);
    node_s* first_state = new_node(TYPE_STATE, {.konst = NAN}, get_statement(text_info), NULL);
    node_s** last_state = &first_state->right;

    while ((*text_info->cur_token)->type != RBRA_T && (*text_info->cur_token)->type != EOF_T) {
        *last_state = new_node(TYPE_STATE, {.konst = NAN}, get_statement(text_info), NULL);
        last_state = &(*last_state)->right;
    }

    return first_state;
}


node_s* get_statement(text_info_s* text_info) {
    assert(text_info != NULL); // TODO verify

    if ((*text_info->cur_token)->type == IF_T) {
        return get_selection_statement(text_info);
    }

    node_s* val = get_additive_statement(text_info);

    if ((*text_info->cur_token)->type != SEMICOL_T) {
        syntax_error("expected ;");
    }

    text_info->cur_token++;

    LOG_OK("");
    return val;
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

            case VAR_T:
                return get_identifier(text_info);

            case CONST_T:
                return get_const(text_info);

            default:
                LOG_ERROR("incorrect switch");
                return NULL;
        }
    }
}

node_s* get_identifier(text_info_s* text_info) {
    assert(text_info != NULL); // TODO verify

    token_s* token = *text_info->cur_token;
    text_info->cur_token++;

    LOG_OK("");
    return new_node(TYPE_VAR, {.name = token->data.name}, NULL, NULL);
}


node_s* get_const(text_info_s* text_info) {
    assert(text_info != NULL); // TODO verify

    token_s* token = *text_info->cur_token;
    text_info->cur_token++;

    LOG_OK("");
    return new_node(TYPE_CONST, {.konst = token->data.value}, NULL, NULL);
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

