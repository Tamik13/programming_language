#include <assert.h>

#include "../../include/frontend/write.h"

void print_postorder(FILE* file, node_s* node) {
    if (node == NULL) {
        fprintf(file, "(NULL)");
        return;
    }

    fprintf(file, "(%s", node_to_str(node));

    if (node->left != NULL || node->right != NULL) {
        print_postorder(file, node->left);
        print_postorder(file, node->right);
    }

    fprintf(file, ")");

    return;
}

const char* token_to_str(const token_s* const token) {
    assert(token != NULL);

    switch (token->type) {
        case MUL_T:
            return "*";

        case PL_T:
            return "+";

        case MIN_T:
            return "-";

        case DIV_T:
            return "/";

        case CONST_T: {
            const size_t MAX_STR_NUM_SIZE = 100;
            char* str_num = (char*)calloc(MAX_STR_NUM_SIZE, sizeof(char));
            snprintf(str_num, MAX_STR_NUM_SIZE, "%lg", token->data.value);

            return str_num;
        }

        case RPAR_T:
            return ")";

        case LPAR_T:
            return "(";

        case SEMICOL_T:
            return ";";

        case IDENT_T:
            return token->data.name;

        case LBRA_T:
            return "{";

        case RBRA_T:
            return "}";

        case EOF_T:
            return "";

        case IF_T:
            return "if";

        case INIT_T:
            return "init";

        case EQU_T:
            return "=";

        case DEF_T:
            return "def";

        case RET_T:
            return "return";

        case COMMA_T:
            return ",";

        case IN_T:
            return "input";

        case OUT_T:
            return "print";

        default:
            LOG_ERROR("incorrect switch");
            return NULL;
    }
}


const char* node_to_str(const node_s* const node) {
    assert(node != NULL);

    switch (node->type) {

        case TYPE_KEYWORD:
            switch (node->data.keyword) {

                case IF_K:
                    return "if";

                case WHILE_K:
                    return "while";

                case INIT_K:
                    return "init";

                case DEF_K:
                    return "def";

                case RET_K:
                    return "return";

                case OUT_K:
                    return "print";

                case IN_K:
                    return "input";

                default:
                    LOG_ERROR("incorrect switch");
                    return NULL;
            }

        case TYPE_OP:
            switch (node->data.op) {

                case OP_MUL:
                    return "*";

                case OP_PLUS:
                    return "+";

                case OP_MINUS:
                    return "-";

                case OP_DIV:
                    return "/";

                case OP_COS:
                    return "cos";

                case OP_SIN:
                    return "sin";

                case OP_EQU:
                    return "=";

                default:
                    LOG_ERROR("incorrect switch");
                    return NULL;
            }

        case TYPE_CONST: {
            const size_t MAX_STR_NUM_SIZE = 100;
            char* str_num = (char*)calloc(MAX_STR_NUM_SIZE, sizeof(char));
            snprintf(str_num, MAX_STR_NUM_SIZE, "%lg", node->data.konst);

            return str_num;
        }

        case TYPE_STATE:
            return ";";

        case TYPE_VAR:
            return node->data.name;

        case TYPE_PARAM:
            return node->data.name;

        case TYPE_FUN:
            return node->data.name;

        case NAT:
        default:
            LOG_ERROR("incorrect switch");
            return NULL;
    }
}

void token_arr_dmp(const text_info_s* const text_info) {
    assert(text_info != NULL);

    for (size_t ind = 0; ind < text_info->count_tokens; ind++) {
        LOG("%s  -  %d", token_to_str(text_info->token_arr[ind]), text_info->token_arr[ind]->type);
    }

    return;
}

