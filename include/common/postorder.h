#ifndef _READER_H
#define _READER_H

#include "../../include/common/bin_tree.h"
#include "../../include/common/symbol_table.h"

size_t read_postorder(char* str_postorder, size_t str_size, node_s** node);
void print_postorder (FILE* file, node_s* node);

ssize_t read_to_buffer(const char* const file_name, char** buffer);
void init_type        (bin_tree_s* op_tree, tables_s* tables, node_s** node);

const char* token_to_str(const token_s* const token);

void token_arr_dmp(const text_info_s* const text_info);

#endif
