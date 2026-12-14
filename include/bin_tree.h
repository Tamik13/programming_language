#ifndef _BIN_TREE
#define _BIN_TREE

#include "../include/debugging.h"

typedef double bin_tree_elem;
#define BNT_MDF "%lg"

enum elem_type_e {
    TYPE_STATE, TYPE_OP, TYPE_VAR, TYPE_CONST, NAT
};

enum op_type_e {
    OP_MUL, OP_PLUS, OP_MINUS, OP_DIV, OP_COS, OP_SIN,
};

enum token_type_e {
    MUL_T, PL_T, MIN_T, DIV_T, EXP_T, LN_T, NUM_T,
    COS_T, SIN_T, RPAR_T, LPAR_T, SEMICOL_T, VAR_T,
    LBRA_T, RBRA_T, EOF_T
};

union token_data_u {
    double value;
    char*  name;
};

union data_elem_u {
    double      konst;
    op_type_e   op;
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

error_code_e bin_tree_assign  (bin_tree_s* const bin_tree);
error_code_e bin_tree_destroy (bin_tree_s* const bin_tree);
error_code_e bin_tree_insert  (bin_tree_s* const bin_tree, node_s** const node, bin_tree_elem elem, elem_type_e elem_type);
error_code_e bin_tree_del_node(bin_tree_s* const bin_tree, node_s** const node);
error_code_e del_node         (node_s** const node);
error_code_e bin_tree_verify  (bin_tree_s* const bin_tree);

void         bin_tree_dmp           (bin_tree_s* const bin_tree);
error_code_e bin_tree_img           (bin_tree_s* const bin_tree);
void         dot_init_node          (FILE*       const dot_file, const node_s* const node);
void         dot_init_edge          (FILE*       const dot_file, const node_s* const first_node, const node_s* const second_node, const char* const color);
error_code_e bin_tree_print_preorder(bin_tree_s* const bin_tree, char**  buffer);

char        math_hash_to_char  (unsigned long hash);
const char* elem_type_to_string(elem_type_e   elem_type);

#endif
