#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <math.h>
#include <unistd.h>
#include <fcntl.h>
#include <wchar.h>
#include <wctype.h>

#include "../../include/common/bin_tree.h"
#include "../../include/common/create_node.h"
#include "../../include/frontend/parser.h"

#define LAST_VOID_TOKEN  (text_info->token_arr)[text_info->count_tokens]
#define LEX_TOKEN(TOKEN) {(text_info->token_arr)[text_info->count_tokens++] = new_token(TOKEN,  {}); text_info->cur_symbol++;}
#define CUR_SYMBOL      *text_info->cur_symbol
#define CUR_SYMBOL_ADDR  text_info->cur_symbol
#define CUR_TOKEN_ADDR   text_info->cur_token
#define CUR_SYMBOL_IND   (size_t)(text_info->cur_symbol - text_info->string)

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
        $(CUR_SYMBOL_ADDR)
        switch (*text_info->cur_symbol) {
            case ' ':  case '\n': case '\t':
            case '\r': case '\v': case '\f':
                CUR_SYMBOL_ADDR++;
                break;

            case '+': LEX_TOKEN(PL_T)   break;
            case '-': LEX_TOKEN(MIN_T)  break;
            case '*': LEX_TOKEN(MUL_T)  break;
            case '/': LEX_TOKEN(DIV_T)  break;
            case '=': LEX_TOKEN(EQU_T)  break;
            case '{': LEX_TOKEN(LBRA_T) break;
            case '}': LEX_TOKEN(RBRA_T) break;

            case '(': LEX_TOKEN(LPAR_T) break;
            case ')': LEX_TOKEN(RPAR_T) break;

            case ',': LEX_TOKEN(COMMA_T) break;
            case ';': LEX_TOKEN(SEMICOL_T) break;

            default:
                LAST_VOID_TOKEN = lex_const(text_info);

                if (LAST_VOID_TOKEN != NULL) {
                        text_info->count_tokens++;
                        continue;
                }

                LAST_VOID_TOKEN = lex_keywords(text_info);

                if (LAST_VOID_TOKEN != NULL) {
                        text_info->count_tokens++;
                        continue;
                }

                LAST_VOID_TOKEN = lex_identifier(text_info);

                if (LAST_VOID_TOKEN != NULL) {
                        text_info->count_tokens++;
                        continue;
                }

                return syntax_error(LAST_VOID_TOKEN, "incorrect symbol");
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
        return NULL;
    }

    CUR_SYMBOL_ADDR = end_num;

    return new_token(CONST_T, {.value = val});
}


token_s* lex_keywords(text_info_s* text_info) {
    assert(text_info != NULL);

    ssize_t keyword_num = find_keyword(CUR_SYMBOL_ADDR);

    if (keyword_num != -1) {
        CUR_SYMBOL_ADDR += keyword_names[keyword_num].len;
        return new_token(keyword_names[keyword_num].keyword, {});
    }

    return NULL;
}


token_s* lex_identifier(text_info_s* text_info) {
    assert(text_info != NULL);

    const size_t MAX_NAME_SIZE = 30;
    char* name = (char*)calloc(MAX_NAME_SIZE, sizeof(char*));
    size_t name_size = read_name(text_info->string, name, CUR_SYMBOL_IND, text_info->str_size);

    if (name_size == 0) {
        syntax_error(LAST_VOID_TOKEN, "incorrect symbol");
        return NULL;
    }

    CUR_SYMBOL_ADDR += name_size;

    return new_token(IDENT_T, {.name = name});
}


#undef LAST_VOID_TOKEN
#undef LEX_TOKEN
#undef CUR_SYMBOL
#undef CUR_SYMBOL_ADDR
#undef CUR_TOKEN_ADDR
#undef CUR_SYMBOL_IND
