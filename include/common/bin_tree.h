#ifndef _BIN_TREE_H
#define _BIN_TREE_H

#include "../../include/common/debugging.h"

typedef double bin_tree_elem;
#define BNT_MDF "%lg"

enum elem_type_e {
    TYPE_KEYWORD, TYPE_STATE, TYPE_OP, TYPE_VAR, TYPE_FUN, TYPE_CONST, NAT
};

enum op_type_e {
    OP_MUL, OP_PLUS, OP_MINUS, OP_DIV, OP_COS, OP_SIN, OP_EQU
};

enum keyword_e {
    IF_K, WHILE_K, INIT_K
};

enum token_type_e {
    MUL_T     = 0,
    PL_T      = 1,
    MIN_T     = 2,
    DIV_T     = 3,
    CONST_T   = 4,
    COS_T     = 5,
    SIN_T     = 6,
    RPAR_T    = 7,
    LPAR_T    = 8,
    SEMICOL_T = 9,
    LBRA_T    = 10,
    RBRA_T    = 11,
    EOF_T     = 12,
    IF_T      = 13,
    INIT_T    = 14,
    DEF_T     = 15,
    IDENT_T   = 16,
    WHILE_T   = 17,
    EQU_T     = 18,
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
