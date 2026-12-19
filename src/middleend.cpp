#include <stdio.h>
#include <assert.h>
#include <math.h>

#include "../include/common/bin_tree.h"
#include "../include/common/create_node.h"
#include "../include/common/symbol_table.h"
#include "../include/common/postorder.h"

#define FIND_VAR(node) find_var(tables->var_table, tables->var_table_size, (*node)->data.name)
#define FIND_FUN(node) find_fun(tables->fun_table, tables->fun_table_size, (*node)->data.name)
#define VAR_TABLE_ADD(node) var_table_add(&tables->var_table, &tables->var_table_size, &tables->var_table_capacity, (node)->data.name)
#define FUN_TABLE_ADD(node) fun_table_add(&tables->fun_table, &tables->fun_table_size, &tables->fun_table_capacity, (node)->data.name)

error_code_e make_postorder_file(bin_tree_s* op_tree);

error_code_e branch_simplify(bin_tree_s* op_tree, node_s* node);
error_code_e branch_destroy (bin_tree_s* op_tree, node_s* node);

double node_solve(node_s* node);
double solve_exp (double num, double exp);

error_code_e conv_consts   (bin_tree_s* op_tree, node_s* node);
error_code_e plus_simplify (bin_tree_s* op_tree, node_s* node);
error_code_e minus_simplify(bin_tree_s* op_tree, node_s* node);
error_code_e mul_simplify  (bin_tree_s* op_tree, node_s* node);

bool is_const(node_s* node);

void change_to_left_son (bin_tree_s* bin_tree, node_s* node);
void change_to_right_son(bin_tree_s* bin_tree, node_s* node);

node_s* op_pl (node_s* first_node, node_s* second_node);
node_s* op_min(node_s* first_node, node_s* second_node);
node_s* op_mul(node_s* first_node, node_s* second_node);
node_s* op_div(node_s* first_node, node_s* second_node);
node_s* op_sin(node_s* first_node, node_s* second_node);
node_s* op_cos(node_s* first_node, node_s* second_node);

node_s* const_node();
node_s* zero_node ();
node_s* one_node  ();
node_s* m_one_node();

node_s* var_x_node();

bool is_rson_one (node_s* node);
bool is_lson_one (node_s* node);
bool is_rson_zero(node_s* node);
bool is_lson_zero(node_s* node);

bool del_null    (bin_tree_s* op_tree, tables_s* tables,node_s** node);
bool init_const  (node_s** node);
bool init_op     (bin_tree_s* op_tree, tables_s* tables, node_s** node);
bool init_var    (bin_tree_s* op_tree, tables_s* tables, node_s** node);
bool init_state  (bin_tree_s* op_tree, tables_s* tables, node_s** node);
bool init_fun    (bin_tree_s* op_tree, tables_s* tables, node_s** node);
bool init_keyword(bin_tree_s* op_tree, tables_s* tables, node_s** node);

int main() {
    SAFE_CALL( log_start(), )

    char* str_postorder = NULL;
    size_t str_size = read_to_buffer("./src/postorder.txt", &str_postorder);

    bin_tree_s new_tree = {};
    read_postorder(str_postorder + 1, str_size - 2, &new_tree.root);
    new_tree.count_nodes = count_nodes(new_tree.root);

    tables_s tables = {};
    tables_init(&tables);

    init_type(&new_tree, &tables, &new_tree.root);

    bin_tree_dmp(&new_tree);

    branch_simplify(&new_tree, new_tree.root);

    make_postorder_file(&new_tree);

    SAFE_CALL( log_end(), )
}


error_code_e make_postorder_file(bin_tree_s* op_tree) {

    FILE* postorder_file = fopen("./src/postorder.txt", "w");

    if (postorder_file == NULL) {
        LOG_ERROR("cant open postorder file");
        return ERROR_DURING_OPEN;
    }

    bin_tree_dmp(op_tree);

    print_postorder(postorder_file, op_tree->root);

    fclose(postorder_file);
    return SUCCESS;
}


error_code_e branch_simplify(bin_tree_s* bin_tree, node_s* node) {
    assert(node != NULL);

    if (node->left != NULL) {
        SAFE_CALL( branch_simplify(bin_tree, node->left), )
    }

    if (node->right != NULL) {
        SAFE_CALL( branch_simplify(bin_tree, node->right), )
    }

    if (node->left == NULL || node->right == NULL) {
        return SUCCESS;
    }

    SAFE_CALL( conv_consts   (bin_tree, node), )
    SAFE_CALL( plus_simplify (bin_tree, node), )
    SAFE_CALL( minus_simplify(bin_tree, node), )
    SAFE_CALL( mul_simplify  (bin_tree, node), )

    LOG_OK("brunch simplify successfully");
    return SUCCESS;
}


error_code_e branch_destroy (bin_tree_s* bin_tree, node_s* node) {
    assert(node     != NULL);
    assert(bin_tree != NULL);

    if (node->left  != NULL) branch_destroy(bin_tree, node->left);
    if (node->right != NULL) branch_destroy(bin_tree, node->right);

    bin_tree_del(bin_tree, &node);

    return SUCCESS;
}


double node_solve(node_s* node) {
    assert(node        != NULL);

    if (node->type == TYPE_CONST) {
        return node->data.konst;
    }

    switch (node->data.op) {
            case OP_PLUS:
                return node_solve(node->left) + node_solve(node->right);

            case OP_MINUS:
                return node_solve(node->left) - node_solve(node->right);

            case OP_MUL:
                return node_solve(node->left) * node_solve(node->right);

            case OP_DIV: {
                double rhs = node_solve(node->right);

                if (rhs == 0) return NAN;

                return node_solve(node->left) / rhs;
            }

            case OP_SIN:
                return sin(node_solve(node->left));

            case OP_COS:
                return cos(node_solve(node->left));

            default:
                LOG_ERROR("Incorrect param");
        }

    return NAN;
}


double solve_exp(double num, double exp) {

    double res = 1;

    for (size_t i = 0; i < exp; i++) {
        res *= num;
    }

    return res;
}


error_code_e conv_consts(bin_tree_s* bin_tree, node_s* node) {
    assert(node     != NULL);
    assert(bin_tree != NULL);

    if (node->left->type == TYPE_CONST && node->right->type == TYPE_CONST) {
        assert(node->type == TYPE_OP);

        data_elem_u new_data = {};
        new_data.konst = node_solve(node);

        if (isnan(new_data.konst)) {
            LOG_ERROR("cant solve node");
            return INCORRECT_PARAM;
        }

        init_node(node, TYPE_CONST, new_data, NULL, NULL);

        bin_tree_del(bin_tree, &node->left);
        bin_tree_del(bin_tree, &node->right);

    }

    LOG_OK("conv_consts successfully");
    return SUCCESS;
}


error_code_e plus_simplify (bin_tree_s* bin_tree, node_s* node) {
    assert(node     != NULL);
    assert(bin_tree != NULL);

    if (node->type != TYPE_OP || node->data.op != OP_PLUS) {
        return SUCCESS;
    }

    if (is_lson_zero(node) && is_const(node->left)) {
        change_to_right_son(bin_tree, node);

    } else if (is_rson_zero(node) && is_const(node->right)){
        change_to_left_son(bin_tree, node);
    }

    LOG_OK("plus_simplify successfully");
    return SUCCESS;
}


error_code_e minus_simplify(bin_tree_s* bin_tree, node_s* node) {
    assert(node     != NULL);
    assert(bin_tree != NULL);

    if (node->type != TYPE_OP || node->data.op != OP_MINUS) {
        return SUCCESS;
    }

    if (is_lson_zero(node) && is_const(node->left)) {
        change_to_right_son(bin_tree, node);

    } else if (is_rson_zero(node) && is_const(node->right)) {
        change_to_left_son(bin_tree, node);
    }

    LOG_OK("minus_simplify successfully");
    return SUCCESS;
}


error_code_e mul_simplify  (bin_tree_s* bin_tree, node_s* node) {
    assert(bin_tree != NULL);
    assert(node     != NULL);

    if (node->type != TYPE_OP || node->data.op != OP_MUL) {
        return SUCCESS;
    }

    if ((is_lson_zero(node) && is_const(node->left)) ||
        (is_rson_zero(node) && is_const(node->right))) { // TODO DSL для условий

        bin_tree_del(bin_tree, &node->left);
        bin_tree_del(bin_tree, &node->right);

        init_node(node, TYPE_CONST, {.konst = 0}, NULL, NULL);

    } else if (is_lson_one(node) && is_const(node->left)) {
        change_to_right_son(bin_tree, node);

    } else if (is_rson_one(node) && is_const(node->right)) {
        change_to_left_son(bin_tree, node);
    }

    LOG_OK("mul_simplify successfully");
    return SUCCESS;
}


bool is_const(node_s* node) {
    assert(node != NULL);
    return node->type == TYPE_CONST;
}


bool is_brunch_const(node_s* node) {
    assert(node != NULL);
    if (node == NULL) {
        return false;

    } else if (node->type == TYPE_VAR) {
        return false;

    } else if (node->type == TYPE_CONST) {
        return true;

    } else {
        return is_brunch_const(node->left) && is_brunch_const(node->right);
    }
}


void change_to_left_son (bin_tree_s* bin_tree, node_s* node) {
    assert(node != NULL);
    assert(bin_tree != NULL);

    node_s* left_son  = node->left;
    node_s* right_son = node->right;

    init_node(node, node->left->type, node->left->data, node->left->left, node->left->right);

    bin_tree_del(bin_tree, &left_son);
    bin_tree_del(bin_tree, &right_son);

    return;
}


void change_to_right_son(bin_tree_s* bin_tree, node_s* node) {
    assert(node != NULL);
    assert(bin_tree != NULL);

    node_s* left_son  = node->left;
    node_s* right_son = node->right;

    init_node(node, node->right->type, node->right->data, node->right->left, node->right->right);

    bin_tree_del(bin_tree, &left_son);
    bin_tree_del(bin_tree, &right_son);

    return;
}


bool is_rson_one(node_s* node) {
    assert(node != NULL);

    return node->right->data.konst == 1;
}


bool is_lson_one(node_s* node) {
    assert(node != NULL);

    return node->left->data.konst == 1;
}


bool is_rson_zero(node_s* node) {
    assert(node != NULL);

    return node->right->data.konst == 0;
}


bool is_lson_zero(node_s* node) {
    assert(node != NULL);

    return node->left->data.konst == 0;
}
