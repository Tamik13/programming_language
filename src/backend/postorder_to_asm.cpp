#include <stdio.h>
#include <assert.h>
#include <ctype.h>

#include "../../include/common/bin_tree.h"
#include "../../include/common/create_node.h"
#include "../../include/common/symbol_table.h"
#include "../../include/frontend/write.h"

#define FIND_VAR(node) find_var(tables->var_table, tables->var_table_size, (*node)->data.name)
#define FIND_FUN(node) find_fun(tables->fun_table, tables->fun_table_size, (*node)->data.name)
#define VAR_TABLE_ADD(node) var_table_add(&tables->var_table, &tables->var_table_size, &tables->var_table_capacity, (node)->data.name)
#define FUN_TABLE_ADD(node) fun_table_add(&tables->fun_table, &tables->fun_table_size, &tables->fun_table_capacity, (node)->data.name)

#define PUSH(val)  fprintf(asm_file, "push " #val "\n");
#define POP(sours) fprintf(asm_file, "pop " #sours "\n");
#define PUSH_RAM(addr) fprintf(asm_file, "push [%zu]\n", addr);
#define POP_RAM(addr)  fprintf(asm_file, "pop [%zu]\n", addr);

#define JE_IF_MARK(num) fprintf(asm_file,  "je :endif%zu\n", if_number);
#define IF_MARK(num)    fprintf(asm_file, ":endif%zu\n", if_number);

#define PUSH_LEFT_ARGS  gen_asm(asm_file, tables, &(*node)->left);
#define PUSH_RIGHT_ARGS gen_asm(asm_file, tables, &(*node)->right);

#define CALL_FUN(fun) fprintf(asm_file, "cal :%s\n", fun);
#define DEF_FUN(fun)  fprintf(asm_file, ":%s\n", fun);

#define ADD fprintf(asm_file, "add\n");
#define MUL fprintf(asm_file, "mul\n");
#define DIV fprintf(asm_file, "div\n");
#define RET fprintf(asm_file, "ret\n");
#define IN  fprintf(asm_file, "in\n");
#define OUT fprintf(asm_file, "out\n");

bool del_null    (bin_tree_s* op_tree, tables_s* tables,node_s** node);
bool init_const  (node_s** node);
bool init_op     (bin_tree_s* op_tree, tables_s* tables, node_s** node);
bool init_var    (bin_tree_s* op_tree, tables_s* tables, node_s** node);
bool init_state  (bin_tree_s* op_tree, tables_s* tables, node_s** node);
bool init_fun    (bin_tree_s* op_tree, tables_s* tables, node_s** node);
bool init_keyword(bin_tree_s* op_tree, tables_s* tables, node_s** node);

void gen_keyword(FILE* asm_file, tables_s* tables, node_s** node);
void gen_op     (FILE* asm_file, tables_s* tables, node_s** node);
void gen_var    (FILE* asm_file, tables_s* tables, node_s** node);
void gen_fun    (FILE* asm_file, tables_s* tables, node_s** node);

void gen_def(FILE* asm_file, tables_s* tables, node_s** node);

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


void gen_asm(FILE* asm_file, tables_s* tables, node_s** node) {
    assert(tables != NULL);
    assert(node   != NULL);

    if ((*node) == NULL) return;

    switch ((*node)->type) {

        case TYPE_STATE:
            PUSH_LEFT_ARGS
            PUSH_RIGHT_ARGS
            return;

        case TYPE_KEYWORD:
            gen_keyword(asm_file, tables, node);
            return;

        case TYPE_OP:
            gen_op(asm_file, tables, node);
            return;

        case TYPE_CONST:
            fprintf(asm_file, "push %lg\n", (*node)->data.konst);
            return;

        case TYPE_VAR:
            gen_var(asm_file, tables, node);
            return;

        case TYPE_FUN:
            gen_fun(asm_file, tables, node);
            return;

        default:
            LOG_ERROR(node_to_str(*node));
            LOG_ERROR("incorrect switch");
    }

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

            default:
                return false;
        }

        init_type(op_tree, tables, &(*node)->left);
        init_type(op_tree, tables, &(*node)->right);
        return true;
    }

    return false;
}


void gen_keyword(FILE* asm_file, tables_s* tables, node_s** node) {
    assert(asm_file != NULL);
    assert(tables   != NULL);
    assert(node     != NULL);
    assert(*node    != NULL);

    static size_t label_id = 0;

    switch ((*node)->data.keyword) {

        case IF_K: {
            size_t if_number = label_id++;

            PUSH_LEFT_ARGS;
            PUSH(0)
            JE_IF_MARK(if_number)
            PUSH_RIGHT_ARGS;
            IF_MARK(if_number)

            return;
        }
        case INIT_K:
            return;

        case RET_K:

            PUSH_LEFT_ARGS
            POP(rax)
            RET

            return;

        case DEF_K: {
            assert(((*node)->left)->type == TYPE_FUN);
            fun_s* fun = FIND_FUN(&(*node)->left);
            assert(fun != NULL);

            DEF_FUN(fun->name)

            const   size_t MAX_PARAMS  = 32;
            node_s* params[MAX_PARAMS] = {};
            size_t  count_params       = 0;

            for (node_s* param = (*node)->left->left; param != NULL && count_params < MAX_PARAMS; param = param->left) {
                params[count_params++] = param;
            }

            for (size_t ind = count_params; ind > 0; ind--) {
                var_s* var = find_var(tables->var_table, tables->var_table_size, params[ind - 1]->data.name);
                assert(var != NULL);

                POP_RAM(var->addr)
            }

            PUSH_RIGHT_ARGS
            PUSH(0)
            POP(rax)
            RET

            return;
        }

        case OUT_K:

            PUSH_LEFT_ARGS
            OUT
            POP(rdx)

            return;

        case IN_K: {
            assert((*node)->left->type == TYPE_VAR);
            var_s* var = FIND_VAR(&(*node)->left);

            IN
            POP_RAM(var->addr)

            return;
        }

        default:
            LOG_ERROR("incorrect switch");
            return;
    }
}


void gen_op(FILE* asm_file, tables_s* tables, node_s** node) {
    assert(asm_file != NULL);
    assert(tables   != NULL);
    assert(node     != NULL);
    assert(*node    != NULL);

    switch ((*node)->data.op) {

        case OP_MUL:

            PUSH_LEFT_ARGS
            PUSH_RIGHT_ARGS
            MUL

            return;

        case OP_DIV:

            PUSH_LEFT_ARGS
            PUSH_RIGHT_ARGS
            DIV

            return;

        case OP_PLUS:

            PUSH_LEFT_ARGS
            PUSH_RIGHT_ARGS
            ADD

            return;

        case OP_MINUS:

            PUSH_LEFT_ARGS
            PUSH_RIGHT_ARGS
            PUSH(-1)
            MUL
            ADD

            return;

        case OP_EQU: {
            assert((*node)->left->type == TYPE_VAR);
            var_s* var = FIND_VAR(&(*node)->left);

            PUSH_RIGHT_ARGS
            POP_RAM(var->addr)

            return;
        }

        default:
            LOG_ERROR(node_to_str(*node));
            LOG_ERROR("incorrect switch");
            return;
    }

    return;
}


void gen_var(FILE* asm_file, tables_s* tables, node_s** node) {
    assert(asm_file != NULL);
    assert(tables   != NULL);
    assert(node     != NULL);
    assert(*node    != NULL);

    var_s* var = FIND_VAR(node);
    assert(var != NULL);

    PUSH_RAM(var->addr)

    return;
}


void gen_fun(FILE* asm_file, tables_s* tables, node_s** node) {
    assert(asm_file != NULL);
    assert(tables   != NULL);
    assert(node     != NULL);
    assert(*node    != NULL);

    fun_s* fun = FIND_FUN(node);
    assert(fun != NULL);

    for (size_t ind = 0; ind < tables->var_table_size; ind++) {
        PUSH_RAM(tables->var_table[ind].addr);
    }

    PUSH_LEFT_ARGS
    CALL_FUN(fun->name)

    for (size_t ind = tables->var_table_size; ind > 0; ind--) {
        POP_RAM(tables->var_table[ind - 1].addr)
    }

    PUSH(rax)

    return;
}
