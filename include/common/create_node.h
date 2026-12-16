#ifndef _CREATE_NODE_H
#define _CREATE_NODE_H

#include "../../include/common/bin_tree.h"

token_s* new_token(token_type_e type, token_data_u data);

node_s* new_node (elem_type_e type, data_elem_u value, node_s*     left,  node_s* right);
void    init_node(node_s*     node, elem_type_e type,  data_elem_u value, node_s* left,  node_s* right);

node_s* branch_cpy(node_s* node);

node_s* op_pl (node_s* first_node, node_s* second_node);
node_s* op_min(node_s* first_node, node_s* second_node);
node_s* op_mul(node_s* first_node, node_s* second_node);
node_s* op_div(node_s* first_node, node_s* second_node);
node_s* op_sin(node_s* first_node, node_s* second_node);
node_s* op_cos(node_s* first_node, node_s* second_node);
node_s* op_exp(node_s* first_node, node_s* second_node);
node_s* op_ln (node_s* first_node, node_s* second_node);

node_s* const_node(double value);
node_s* zero_node ();
node_s* one_node  ();
node_s* m_one_node();

node_s* var_node(const char* node);

ssize_t count_nodes(node_s* node);

#endif
