#include <stdio.h>
#include <assert.h>

#include "../../include/common/bin_tree.h"
#include "../../include/common/create_node.h"
#include "../../include/common/symbol_table.h"
#include "../../include/frontend/write.h"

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
            (*node)->type = TYPE_VAR;
            str_postorder[ind] = '\0';

            return ind;
        }
    }

    return 0;
}


void init_type(bin_tree_s* op_tree, tables_s* tables, node_s** node) {
    assert(op_tree != NULL);
    assert(tables != NULL);
    assert(node != NULL); // TODO разбить на функции

    if (*node == NULL) return;

    if ('0' <= (*node)->data.name[0] && (*node)->data.name[0] <= '9' ||
        ((*node)->data.name[0] == '-' && (*node)->data.name[1] != '\0')) {

        (*node)->type = TYPE_CONST;
        (*node)->data.konst = strtod((*node)->data.name, NULL);
        return;
    }

    switch ((*node)->data.name[0]) {
        case '+':
            (*node)->type = TYPE_OP;
            (*node)->data.op = OP_PLUS;
            init_type(op_tree, tables, &(*node)->left);
            init_type(op_tree, tables, &(*node)->right);
            return;

        case '-':
            (*node)->type = TYPE_OP;
            (*node)->data.op = OP_MINUS;
            init_type(op_tree, tables, &(*node)->left);
            init_type(op_tree, tables, &(*node)->right);
            return;

        case '*':
            (*node)->type = TYPE_OP;
            (*node)->data.op = OP_MUL;
            init_type(op_tree, tables, &(*node)->left);
            init_type(op_tree, tables, &(*node)->right);
            return;

        case '/':
            (*node)->type = TYPE_OP;
            (*node)->data.op = OP_DIV;
            init_type(op_tree, tables, &(*node)->left);
            init_type(op_tree, tables, &(*node)->right);
            return;

        case '=':
            (*node)->type = TYPE_OP;
            (*node)->data.op = OP_EQU;
            init_type(op_tree, tables, &(*node)->left);
            init_type(op_tree, tables, &(*node)->right);
            return;
    }

    if (is_str_equal((*node)->data.name, ";")) {
        (*node)->type = TYPE_STATE;
        init_type(op_tree, tables, &(*node)->left);
        init_type(op_tree, tables, &(*node)->right);
        return;
    }

    if (is_str_equal((*node)->data.name, "NULL")) {
        bin_tree_del(op_tree , node);
        return;
    }

    var_s* is_var = find_var(tables->var_table, tables->var_table_size, (*node)->data.name);

    if (is_var != NULL) {
        (*node)->type = TYPE_VAR;
        return;
    }

    fun_s* is_fun = find_fun(tables->fun_table, tables->fun_table_size, (*node)->data.name);

    if (is_fun != NULL) {
        (*node)->type = TYPE_FUN;
        init_type(op_tree, tables, &(*node)->left);
        init_type(op_tree, tables, &(*node)->right);
        return;
    }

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
                (*node)->left->type = TYPE_VAR;
                var_table_add(&tables->var_table, &tables->var_table_size, &tables->var_table_capacity, (*node)->left->data.name);
                bin_tree_del(op_tree , &(*node)->right);
                return;

            case RET_T:
                (*node)->data.keyword = RET_K;
                break;

            case DEF_T: {
                (*node)->left->type = TYPE_FUN;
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

            default:
                LOG_ERROR("incorrect switch");
                return;
        }
    }

    init_type(op_tree, tables, &(*node)->left);
    init_type(op_tree, tables, &(*node)->right);

    return;
}


void gen_asm(FILE* asm_file, tables_s* tables, node_s** node) {
    assert(tables != NULL);
    assert(node   != NULL);
    static size_t label_id = 0;// TODO dsl

    if ((*node) == NULL) return;

    switch ((*node)->type) {

        case TYPE_STATE:
            gen_asm(asm_file, tables, &(*node)->left);
            gen_asm(asm_file, tables, &(*node)->right);
            return;

        case TYPE_KEYWORD:
            switch ((*node)->data.keyword) {

                case IF_K: {
                    size_t if_number = label_id++;
                    gen_asm(asm_file, tables, &(*node)->left);
                    fprintf(asm_file, "push 0\n");
                    fprintf(asm_file, "je :endif%zu\n", if_number);
                    gen_asm(asm_file, tables, &(*node)->right);
                    fprintf(asm_file, ":endif%zu\n", if_number);
                    return;
                }
                case INIT_K:
                    return;

                case RET_K:
                    gen_asm(asm_file, tables, &(*node)->left);
                    fprintf(asm_file, "pop [rax]\n");
                    fprintf(asm_file, "ret\n");
                    return;

                case DEF_K: {
                    assert(((*node)->left)->type == TYPE_FUN);
                    fun_s* fun = find_fun(tables->fun_table, tables->fun_table_size, ((*node)->left)->data.name);
                    assert(fun != NULL);

                    fprintf(asm_file, ":%s\n", fun->name);
                    gen_asm(asm_file, tables, &(*node)->right);
                    if (is_str_equal(fun->name, "main")) fprintf(asm_file, "hlc\n");
                    return;
                }

                default:
                    $(node_to_str(*node))
                    LOG_ERROR("incorrect switch");
                    return;
            }

        case TYPE_OP:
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

        case TYPE_CONST:
            fprintf(asm_file, "push %lg\n", (*node)->data.konst);
            return;

        case TYPE_VAR: {
            var_s* var = find_var(tables->var_table, tables->var_table_size, (*node)->data.name);
            assert(var != NULL);
            fprintf(asm_file, "push [%zu]\n", var->addr);
            return;
        }

        case TYPE_FUN: {
            fun_s* fun = find_fun(tables->fun_table, tables->fun_table_size, (*node)->data.name);
            assert(fun != NULL);

            gen_asm(asm_file, tables, &(*node)->left);
            fprintf(asm_file, "cal :%s\n", fun->name);
            fprintf(asm_file, "pop rax\n");
            return;
        }

        default:
            $(node_to_str(*node))
            LOG_ERROR("incorrect switch");

    }

    return;
}
