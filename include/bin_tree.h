#ifndef _BIN_TREE_H
#define _BIN_TREE_H

#include "../include/debugging.h"

typedef double bin_tree_elem;
#define BNT_MDF "%lg"

enum elem_type_e {
    TYPE_KEYWORD, TYPE_STATE, TYPE_OP, TYPE_VAR, TYPE_CONST, NAT
};

enum op_type_e {
    OP_MUL, OP_PLUS, OP_MINUS, OP_DIV, OP_COS, OP_SIN,
};

enum keyword_e {
    IF_K, WHILE_K
};

enum token_type_e {
    MUL_T, PL_T, MIN_T, DIV_T, CONST_T,
    COS_T, SIN_T, RPAR_T, LPAR_T, SEMICOL_T,
    VAR_T, LBRA_T, RBRA_T, EOF_T, IF_T
};

union token_data_u {
    double value;
    char*  name;
};

union data_elem_u {
    double      konst;
    op_type_e   op;
    keyword_e   keyword;
    const char* name;
};

struct token_s {
    token_type_e type;
    token_data_u data;
};

struct node_s {
    elem_type_e type;
    data_elem_u data;
    node_s*     left;
    node_s*     right;
};

struct bin_tree_s {
    node_s* root;
    ssize_t count_nodes;
};

error_code_e bin_tree_assign (bin_tree_s* const bin_tree);
error_code_e bin_tree_destroy(bin_tree_s* const bin_tree);
error_code_e bin_tree_insert (bin_tree_s* const bin_tree, node_s** const node, bin_tree_elem elem, elem_type_e elem_type);
void         bin_tree_del    (bin_tree_s* const bin_tree, node_s** const node);
void         brunch_destroy  (bin_tree_s* const bin_tree, node_s* node);
error_code_e bin_tree_verify (bin_tree_s* const bin_tree);

void bin_tree_dmp      (bin_tree_s* const bin_tree);
void bin_tree_img      (bin_tree_s* const bin_tree);
void dot_print_bin_tree(node_s* node, FILE* dot_file);
void dot_init_node     (FILE* const dot_file, const node_s* const node);
void dot_init_edge     (FILE* const dot_file, const node_s* const first_node, const node_s* const second_node, const char* const color);

char        op_to_char  (unsigned long hash);
const char* elem_type_to_string(elem_type_e   elem_type);

#endif
