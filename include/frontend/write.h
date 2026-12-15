#ifndef _WRITE_H
#define _WRITE_H

#include "../../include/common/bin_tree.h"
#include "../../include/frontend/parser.h"

void print_postorder(FILE* file, node_s* node);

const char* token_to_str(const token_s* const token);
const char* node_to_str (const node_s*  const node);

void token_arr_dmp(const text_info_s* const text_info);

#endif
