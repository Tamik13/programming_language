#include <stdio.h>
#include <assert.h>
#include <ctype.h>

#include "../../include/common/bin_tree.h"
#include "../../include/common/create_node.h"
#include "../../include/common/symbol_table.h"
#include "../../include/frontend/write.h"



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
            gen_asm(asm_file, tables, &(*node)->left);
            gen_asm(asm_file, tables, &(*node)->right);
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
            $(node_to_str(*node))
            LOG_ERROR("incorrect switch");
    }

    return;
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

    var_s* is_var = find_var(tables->var_table, tables->var_table_size, (*node)->data.name);

    if (is_var != NULL) {
        (*node)->type = TYPE_VAR;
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

    fun_s* is_fun = find_fun(tables->fun_table, tables->fun_table_size, (*node)->data.name);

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
                var_table_add(&tables->var_table, &tables->var_table_size, &tables->var_table_capacity, (*node)->left->data.name);
                bin_tree_del(op_tree , &(*node)->right);
                return true;

            case RET_T:
                (*node)->data.keyword = RET_K;
                break;

            case DEF_T: {
                (*node)->left->type   = TYPE_FUN;
                (*node)->data.keyword = DEF_K;

                fun_table_add(&tables->fun_table, &tables->fun_table_size, &tables->fun_table_capacity, (*node)->left->data.name);
                assert((*node)->left != NULL);
                node_s* param = (*node)->left->left;

                while (param != NULL) {
                    var_table_add(&tables->var_table, &tables->var_table_size, &tables->var_table_capacity, param->data.name);
                    param = param->left;
                }

                break;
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
            gen_asm(asm_file, tables, &(*node)->left);

            fprintf(asm_file, "push 0\n");
            fprintf(asm_file,  "je :endif%zu\n", if_number);

            gen_asm(asm_file, tables, &(*node)->right);

            fprintf(asm_file, ":endif%zu\n", if_number);
            return;
        }
        case INIT_K:
            return;

        case RET_K:
            gen_asm(asm_file, tables, &(*node)->left);

            fprintf(asm_file, "pop rax\n");
            fprintf(asm_file, "push rax\n");
            fprintf(asm_file, "ret\n");
            return;

        case DEF_K: {
            assert(((*node)->left)->type == TYPE_FUN);
            fun_s* fun = find_fun(tables->fun_table, tables->fun_table_size, ((*node)->left)->data.name);
            assert(fun != NULL);

            fprintf(asm_file, ":%s\n", fun->name);

            gen_asm(asm_file, tables, &(*node)->right);

            return;
        }

        case OUT_K:
            gen_asm(asm_file, tables, &(*node)->left);
            fprintf(asm_file, "out\n");
            fprintf(asm_file, "pop rdx\n");
            return;

        case IN_K: {
            assert((*node)->left->type == TYPE_VAR);
            var_s* var = find_var(tables->var_table, tables->var_table_size, (*node)->left->data.name);
            $((*node)->left->data.name)
            fprintf(asm_file, "in\n");
            fprintf(asm_file, "pop [%zu]\n", var->addr);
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
            gen_asm(asm_file, tables, &(*node)->left);
            gen_asm(asm_file, tables, &(*node)->right);
            fprintf(asm_file, "mul\n");
            return;

        case OP_DIV:
            gen_asm(asm_file, tables, &(*node)->left);
            gen_asm(asm_file, tables, &(*node)->right);
            fprintf(asm_file, "div\n");
            return;

        case OP_PLUS:
            gen_asm(asm_file, tables, &(*node)->left);
            gen_asm(asm_file, tables, &(*node)->right);
            fprintf(asm_file, "add\n");
            return;

        case OP_MINUS:
            gen_asm(asm_file, tables, &(*node)->left);
            gen_asm(asm_file, tables, &(*node)->right);
            fprintf(asm_file, "push -1\n");
            fprintf(asm_file, "mul\n");
            fprintf(asm_file, "add\n");
            return;

        case OP_EQU: {
            assert((*node)->left->type == TYPE_VAR);
            gen_asm(asm_file, tables, &(*node)->right);
            var_s* var = find_var(tables->var_table, tables->var_table_size, (*node)->left->data.name);
            fprintf(asm_file, "pop [%zu]\n", var->addr);
            return;
        }

        default:
            $(node_to_str(*node))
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

    var_s* var = find_var(tables->var_table, tables->var_table_size, (*node)->data.name);
    assert(var != NULL);
    fprintf(asm_file, "push [%zu]\n", var->addr);

    return;
}


void gen_fun(FILE* asm_file, tables_s* tables, node_s** node) {
    assert(asm_file != NULL);
    assert(tables   != NULL);
    assert(node     != NULL);
    assert(*node    != NULL);

    fun_s* fun = find_fun(tables->fun_table, tables->fun_table_size, (*node)->data.name);
    assert(fun != NULL);

    gen_asm(asm_file, tables, &(*node)->left);
    fprintf(asm_file, "cal :%s\n", fun->name);
    fprintf(asm_file, "push rax\n");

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
