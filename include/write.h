#ifndef _WRITE_H
#define _WRITE_H

#include "../include/bin_tree.h"
#include "../include/read.h"

const char* token_to_str(const token_s* const token);
const char* node_to_str (const node_s*  const node);

void token_arr_dmp(const text_info_s* const text_info);

#endif
