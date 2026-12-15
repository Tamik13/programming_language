#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <math.h>
#include <unistd.h>
#include <fcntl.h>

#include "../../include/common/bin_tree.h"
#include "../../include/common/create_node.h"
#include "../../include/frontend/parser.h"

#define LAST_VOID_TOKEN  (text_info->token_arr)[text_info->count_tokens]
#define LEX_TOKEN(TOKEN) {(text_info->token_arr)[text_info->count_tokens++] = new_token(TOKEN,  {}); text_info->cur_symbol++;}
#define CUR_SYMBOL       *text_info->cur_symbol
#define CUR_SYMBOL_ADDR   text_info->cur_symbol
#define CUR_TOKEN_ADDR    text_info->cur_token
#define CUR_SYMBOL_IND    (size_t)(text_info->cur_symbol - text_info->string)

token_s* lex_const     (text_info_s* text_info);
token_s* lex_keywords  (text_info_s* text_info);
token_s* lex_identifier(text_info_s* text_info);

size_t read_name(char* string, char* name_buffer, size_t ind, size_t size);

ssize_t lexical_analysis(text_info_s* text_info) {
    assert(text_info != NULL); // TODO verify

    text_info->token_arr = (token_s**)calloc(text_info->str_size + 1, sizeof(token_s*));
    CUR_TOKEN_ADDR       = text_info->token_arr;

    if (text_info->token_arr == NULL) {
        LOG_ERROR("error during calloc op_arr");
        return -1;
    }

    while (CUR_SYMBOL_IND < text_info->str_size) {

        switch (*text_info->cur_symbol) {
            case ' ':  case '\n': case '\t':
            case '\r': case '\v': case '\f':
                CUR_SYMBOL_ADDR++;
                break;

            case '+': LEX_TOKEN(PL_T)  break;
            case '-': LEX_TOKEN(MIN_T) break;
            case '*': LEX_TOKEN(MUL_T) break;
            case '/': LEX_TOKEN(DIV_T) break;

            case '(': LEX_TOKEN(LPAR_T) break;
            case ')': LEX_TOKEN(RPAR_T) break;

            case ';': LEX_TOKEN(SEMICOL_T) break;

            case '0': case '1': case '2': case '3': case '4':
            case '5': case '6': case '7': case '8': case '9':
                LAST_VOID_TOKEN = lex_const(text_info);
                text_info->count_tokens++;
                break;

            default:
                LAST_VOID_TOKEN = lex_keywords(text_info);

                if (LAST_VOID_TOKEN != NULL) {
                        text_info->count_tokens++;
                        continue;
                }

                LAST_VOID_TOKEN = lex_identifier(text_info);

                if (LAST_VOID_TOKEN == NULL) return syntax_error("incorrect symbol");
                text_info->count_tokens++;
        }
    }

    LAST_VOID_TOKEN = new_token(EOF_T, {});

    return text_info->count_tokens;
}


token_s* lex_const(text_info_s* text_info) {
    assert(text_info != NULL); // TODO verify

    char*  end_num = NULL;
    double val     = strtod(text_info->cur_symbol, &end_num);

    if (end_num == CUR_SYMBOL_ADDR) {
        LOG_ERROR("not a num");
        return NULL;
    }

    CUR_SYMBOL_ADDR = end_num;

    return new_token(CONST_T, {.value = val});
}


token_s* lex_keywords(text_info_s* text_info) {
    assert(text_info != NULL);

    struct keyword_s {
        const char* const name;
        token_type_e      keyword;
        size_t            len;
    };

    keyword_s keyword_names[] = {
        {"if",    IF_T,    sizeof("if")    - 1},
        {"while", WHILE_T, sizeof("while") - 1},
        {"init",  INIT_T,  sizeof("init")  - 1}
    };

    for (size_t ind = 0; ind < sizeof(keyword_names) / sizeof(keyword_names[0]); ind++) {

        if (is_str_equal(CUR_SYMBOL_ADDR, keyword_names[ind].name)) {
            CUR_SYMBOL_ADDR += keyword_names[ind].len;
            return new_token(keyword_names[ind].keyword, {});
        }
    }

    return NULL;
}


token_s* lex_identifier(text_info_s* text_info) {
    assert(text_info != NULL);

    const size_t MAX_NAME_SIZE = 30;
    char* name = (char*)calloc(MAX_NAME_SIZE, sizeof(char*));
    size_t name_size = read_name(text_info->string, name, CUR_SYMBOL_IND, text_info->str_size);
    CUR_SYMBOL_ADDR += name_size;

    return new_token(IDENT_T, {.name = name});
}


#undef LAST_VOID_TOKEN
#undef LEX_TOKEN
#undef CUR_SYMBOL
#undef CUR_SYMBOL_ADDR
#undef CUR_TOKEN_ADDR
#undef CUR_SYMBOL_IND
