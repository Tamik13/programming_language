#include <assert.h>
#include <math.h>

#include "../../include/common/bin_tree.h"
#include "../../include/common/create_node.h"


token_s* new_token(token_type_e type, token_data_u data) {
    token_s* token = (token_s*)calloc(1, sizeof(token_s));

    token->type = type;
    token->data = data;

    return token;
}


void init_node(node_s* node, elem_type_e type, data_elem_u value, node_s* left, node_s* right) {
    assert(node != NULL);

    switch (type) {
        case TYPE_OP:
            node->data.op = value.op;
            break;

        case TYPE_CONST:
            node->data.konst = value.konst;
            break;

        case TYPE_VAR:
            node->data.name = value.name;
            break;

        case TYPE_STATE:
            node->data.konst = NAN;
            break;

        case TYPE_KEYWORD:
            node->data.keyword = value.keyword;
            break;

        case TYPE_PARAM:
            node->data.name = value.name;
            break;

        case TYPE_FUN:
            node->data.name = value.name;
            break;

        case NAT:
        default:
            LOG_ERROR("Incorrect switch");
    }

    node->left  = left;
    node->right = right;
    node->type  = type;

    return;
}


node_s* new_node(elem_type_e type, data_elem_u value, node_s* left, node_s* right) {

    node_s* node = (node_s*)calloc(1, sizeof(node_s));
    if (node == NULL) {
        LOG_ERROR("allocation error in calloc new node");
        return NULL;
    }

    init_node(node, type, value, left, right);
    assert(node != NULL);
    return node;
}


node_s* copy_node(node_s* node) {
    assert(node != NULL);

    node_s* node_copy = (node_s*)calloc(1, sizeof(node_s));
    if (node == NULL) {
        LOG_ERROR("allocation error in calloc node copy");
        return NULL;
    }

    init_node(node_copy, node->type, node->data, node->left, node->right);

    return node_copy;
}


node_s* branch_cpy(node_s* node) {

    if (node == NULL) {
        return NULL;
    }

    node_s* node_copy = copy_node  (node);
    node_copy->left   = branch_cpy(node->left);
    node_copy->right  = branch_cpy(node->right);

    return node_copy;
}


node_s* const_node(double value) {
    return new_node(TYPE_CONST, {.konst = value}, NULL, NULL);
}


node_s* zero_node() {
    return const_node(0);
}


node_s* one_node() {
    return const_node(1);
}


node_s* m_one_node() {
    return const_node(-1);
}

node_s* var_node(const char* name)  {
    return new_node(TYPE_VAR, {.name = name}, NULL, NULL);
}


node_s* op_pl(node_s* first_node, node_s* second_node) {
    return new_node(TYPE_OP, {.op = OP_PLUS}, first_node, second_node);
}


node_s* op_min(node_s* first_node, node_s* second_node) {
    return new_node(TYPE_OP, {.op = OP_MINUS}, first_node, second_node);
}


node_s* op_mul(node_s* first_node, node_s* second_node) {
    return new_node(TYPE_OP, {.op = OP_MUL}, first_node, second_node);
}


node_s* op_div(node_s* first_node, node_s* second_node) {
    return new_node(TYPE_OP, {.op = OP_DIV}, branch_cpy(first_node), branch_cpy(second_node));
}


node_s* op_sin(node_s* first_node, node_s* second_node) {
    second_node = NULL;
    return new_node(TYPE_OP, {.op = OP_SIN}, first_node, second_node);
}


node_s* op_cos(node_s* first_node, node_s* second_node) {
    second_node = NULL;
    return new_node(TYPE_OP, {.op = OP_COS}, first_node, second_node);
}


ssize_t count_nodes(node_s* node) {
    if (node == NULL) {
        return 0;
    }

    return count_nodes(node->left) + count_nodes(node->right) + 1;
}
