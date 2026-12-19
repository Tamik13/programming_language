#include <stdio.h>
#include <assert.h>
#include <ctype.h>
#include <unistd.h>
#include <fcntl.h>

#include "../../include/common/bin_tree.h"
#include "../../include/common/create_node.h"
#include "../../include/common/symbol_table.h"
#include "../../include/common/postorder.h"

#define FIND_VAR(node) find_var(tables->var_table, tables->var_table_size, (*node)->data.name)
#define FIND_FUN(node) find_fun(tables->fun_table, tables->fun_table_size, (*node)->data.name)
#define VAR_TABLE_ADD(node) var_table_add(&tables->var_table, &tables->var_table_size, &tables->var_table_capacity, (node)->data.name)
#define FUN_TABLE_ADD(node) fun_table_add(&tables->fun_table, &tables->fun_table_size, &tables->fun_table_capacity, (node)->data.name)

bool del_null    (bin_tree_s* op_tree, tables_s* tables,node_s** node);
bool init_const  (node_s** node);
bool init_op     (bin_tree_s* op_tree, tables_s* tables, node_s** node);
bool init_var    (bin_tree_s* op_tree, tables_s* tables, node_s** node);
bool init_state  (bin_tree_s* op_tree, tables_s* tables, node_s** node);
bool init_fun    (bin_tree_s* op_tree, tables_s* tables, node_s** node);
bool init_keyword(bin_tree_s* op_tree, tables_s* tables, node_s** node);

// <---------------------- READ --------------------------->

size_t read_postorder(char* str_postorder, size_t str_size, node_s** node) {
    assert(str_postorder != NULL);
    *node = new_node(TYPE_VAR, {.name = NULL},  NULL, NULL);

    for (size_t ind = 0; ind < str_size; ind++) {

        if (str_postorder[ind] == '(') {

            if ((*node)->data.name == NULL) {
                (*node)->data.name = str_postorder;
            }

            str_postorder[ind] = '\0';

            if ((*node)->left == NULL) ind += read_postorder(str_postorder + ind + 1, str_size - ind - 1, &(*node)->left);
            else                       ind += read_postorder(str_postorder + ind + 1, str_size - ind - 1, &(*node)->right);

        } else if (str_postorder[ind] == ')') {

            (*node)->data.name = str_postorder;
            (*node)->type      = TYPE_VAR;
            str_postorder[ind] = '\0';

            return ind;
        }
    }

    return 0;
}


void init_type(bin_tree_s* op_tree, tables_s* tables, node_s** node) {
    assert(op_tree != NULL);
    assert(tables  != NULL);
    assert(node    != NULL);

    if (*node == NULL)                       return;
    if (del_null    (op_tree, tables, node)) return;
    if (init_const  (node))                  return;
    if (init_op     (op_tree, tables, node)) return;
    if (init_keyword(op_tree, tables, node)) return;
    if (init_state  (op_tree, tables, node)) return;
    if (init_var    (op_tree, tables, node)) return;
    if (init_fun    (op_tree, tables, node)) return;

    LOG_ERROR("incorrect type");
    return;
}


bool del_null(bin_tree_s* op_tree, tables_s* tables,node_s** node) {
    assert(op_tree != NULL);
    assert(tables  != NULL);
    assert(node    != NULL);

    if (is_str_equal((*node)->data.name, "NULL")) {
        bin_tree_del(op_tree , node);

        return true;
    }


    return false;
}


bool init_const(node_s** node) {
    assert(node  != NULL);
    assert(*node != NULL);

    if (isdigit((*node)->data.name[0]) || ((*node)->data.name[0] == '-' && (*node)->data.name[1] != '\0')) {
        (*node)->type = TYPE_CONST;
        (*node)->data.konst = strtod((*node)->data.name, NULL);
        return true;
    }

    return false;
}


bool init_op(bin_tree_s* op_tree, tables_s* tables,node_s** node) {
    assert(op_tree != NULL);
    assert(tables  != NULL);
    assert(node    != NULL);
    assert(*node   != NULL);

    switch ((*node)->data.name[0]) {

        case '+':
            (*node)->data.op = OP_PLUS;
            break;

        case '-':
            (*node)->data.op = OP_MINUS;
            break;

        case '*':
            (*node)->data.op = OP_MUL;
            break;

        case '/':
            (*node)->data.op = OP_DIV;
            break;

        case '=':
            (*node)->data.op = OP_EQU;
            break;

        default:
            return false;
    }

    (*node)->type = TYPE_OP;
    init_type(op_tree, tables, &(*node)->left);
    init_type(op_tree, tables, &(*node)->right);

    return true;
}


bool init_var(bin_tree_s* op_tree, tables_s* tables, node_s** node) {
    assert(op_tree != NULL);
    assert(tables  != NULL);
    assert(node    != NULL);

    var_s* is_var = FIND_VAR(node);

    if (is_var != NULL) {
        (*node)->type = TYPE_VAR;
        init_type(op_tree, tables, &(*node)->left);
        init_type(op_tree, tables, &(*node)->right);
        return true;
    }

    return false;
}


bool init_state(bin_tree_s* op_tree, tables_s* tables,node_s** node) {
    assert(op_tree != NULL);
    assert(tables  != NULL);
    assert(node    != NULL);

    if (is_str_equal((*node)->data.name, ";")) {
        (*node)->type = TYPE_STATE;
        init_type(op_tree, tables, &(*node)->left);
        init_type(op_tree, tables, &(*node)->right);
        return true;
    }

    return false;
}


bool init_fun(bin_tree_s* op_tree, tables_s* tables, node_s** node) {
    assert(op_tree != NULL);
    assert(tables  != NULL);
    assert(node    != NULL);

    fun_s* is_fun = FIND_FUN(node);

    if (is_fun != NULL) {
        (*node)->type = TYPE_FUN;
        init_type(op_tree, tables, &(*node)->left);
        init_type(op_tree, tables, &(*node)->right);
        return true;
    }

    return false;
}


bool init_keyword(bin_tree_s* op_tree, tables_s* tables, node_s** node) {
    assert(op_tree != NULL);
    assert(tables  != NULL);
    assert(node    != NULL);

    ssize_t is_keyword = find_keyword((*node)->data.name);

    if (is_keyword != -1) {
        (*node)->type = TYPE_KEYWORD;

        switch (keyword_names[is_keyword].keyword) {

            case IF_T:
                (*node)->data.keyword = IF_K;
                break;

            case WHILE_T:
                (*node)->data.keyword = WHILE_K;
                break;

            case INIT_T:
                (*node)->data.keyword = INIT_K;
                (*node)->left->type   = TYPE_VAR;
                VAR_TABLE_ADD((*node)->left);
                bin_tree_del(op_tree , &(*node)->right);
                return true;

            case RET_T:
                (*node)->data.keyword = RET_K;
                break;

            case DEF_T: {
                (*node)->left->type   = TYPE_FUN;
                (*node)->data.keyword = DEF_K;

                FUN_TABLE_ADD((*node)->left);
                assert((*node)->left != NULL);
                node_s* param = (*node)->left->left;

                while (param != NULL) {
                    VAR_TABLE_ADD(param);
                    param = param->left;
                }

                init_type(op_tree, tables, &(*node)->right);
                return true;
            }

            case OUT_T:
                (*node)->data.keyword = OUT_K;
                break;

            case IN_T:
                (*node)->data.keyword = IN_K;
                break;

            case SQRT_T:
                (*node)->data.keyword = SQRT_K;

            default:
                return false;
        }

        init_type(op_tree, tables, &(*node)->left);
        init_type(op_tree, tables, &(*node)->right);
        return true;
    }

    return false;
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

// <---------------------- WRITE --------------------------->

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

        case SQRT_T:
            return "sqrt";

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


