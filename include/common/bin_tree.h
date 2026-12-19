#ifndef _BIN_TREE_H
#define _BIN_TREE_H

#include "../../include/common/debugging.h"

typedef double bin_tree_elem;
#define BNT_MDF "%lg"

enum elem_type_e {
    TYPE_KEYWORD = 0,
    TYPE_STATE   = 1,
    TYPE_OP      = 2,
    TYPE_VAR     = 3,
    TYPE_FUN     = 4,
    TYPE_CONST   = 5,
    TYPE_PARAM   = 6,
    NAT          = 7
};

enum op_type_e {
    OP_MUL   = 0,
    OP_PLUS  = 1,
    OP_MINUS = 2,
    OP_DIV   = 3,
    OP_COS   = 4,
    OP_SIN   = 5,
    OP_EQU   = 6,
};

enum keyword_e {
    IF_K    = 0,
    WHILE_K = 1,
    INIT_K  = 2,
    DEF_K   = 3,
    RET_K   = 4,
    OUT_K   = 5,
    IN_K    = 6,
    SQRT_K  = 7
};

enum token_type_e {
    MUL_T     = 0,
    PL_T      = 1,
    MIN_T     = 2,
    DIV_T     = 3,
    CONST_T   = 4,
    RPAR_T    = 5,
    LPAR_T    = 6,
    SEMICOL_T = 7,
    LBRA_T    = 8,
    RBRA_T    = 9,
    EOF_T     = 10,
    IF_T      = 11,
    INIT_T    = 12,
    IDENT_T   = 13,
    WHILE_T   = 14,
    EQU_T     = 15,
    DEF_T     = 16,
    COMMA_T   = 17,
    RET_T     = 18,
    OUT_T     = 19,
    IN_T      = 20,
    SQRT_T    = 21,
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

ssize_t count_nodes     (node_s* node);
const char* node_to_str (const node_s*  const node);

#endif
