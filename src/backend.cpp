#include <assert.h>

#include "../include/common/bin_tree.h"
#include "../include/common/symbol_table.h"
#include "../include/common/postorder.h"

#define FIND_VAR(node) find_var(tables->var_table, tables->var_table_size, (*node)->data.name)
#define FIND_FUN(node) find_fun(tables->fun_table, tables->fun_table_size, (*node)->data.name)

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

#define ADD  fprintf(asm_file, "add\n");
#define MUL  fprintf(asm_file, "mul\n");
#define DIV  fprintf(asm_file, "div\n");
#define RET  fprintf(asm_file, "ret\n");
#define IN   fprintf(asm_file, "in\n");
#define OUT  fprintf(asm_file, "out\n");
#define SQRT fprintf(asm_file, "sqr\n");
#define HLC  fprintf(asm_file, "hlc\n");

void gen_keyword(FILE* asm_file, tables_s* tables, node_s** node);
void gen_op     (FILE* asm_file, tables_s* tables, node_s** node);
void gen_var    (FILE* asm_file, tables_s* tables, node_s** node);
void gen_fun    (FILE* asm_file, tables_s* tables, node_s** node);

void gen_asm(FILE* asm_file, tables_s* tables, node_s** node);

error_code_e make_asm_file();

int main() {
    SAFE_CALL( log_start(), )

    SAFE_CALL( make_asm_file(), );

    SAFE_CALL( log_end(), )
    return 0;
}


error_code_e make_asm_file() {
    char* str_postorder = NULL;
    size_t str_size = read_to_buffer("./src/postorder.txt", &str_postorder);

    bin_tree_s new_tree = {};
    read_postorder(str_postorder + 1, str_size - 2, &new_tree.root);
    new_tree.count_nodes = count_nodes(new_tree.root);

    tables_s tables = {};
    tables_init(&tables);

    init_type(&new_tree, &tables, &new_tree.root);

    FILE* asm_file = fopen("./src/backend/code.asm", "w");

    if (asm_file == NULL) {
        LOG_ERROR("cant open asm_file");
        return ERROR_DURING_OPEN;
    }

    CALL_FUN("kill_lord_demon")
    HLC

    gen_asm(asm_file, &tables, &new_tree.root);

    fclose(asm_file);
    return SUCCESS;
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

        case SQRT_K:

            PUSH_LEFT_ARGS
            SQRT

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
