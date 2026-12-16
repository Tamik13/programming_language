#ifndef _READER_H
#define _READER_H

#include "../../include/common/bin_tree.h"
#include "../../include/common/symbol_table.h"

void read_postorder(char* str_postorder, size_t str_size, node_s** node);

void init_type(bin_tree_s* op_tree, tables_s* tables, node_s** node);

void gen_asm(FILE* asm_file, tables_s* tables, node_s** node);

#endif
