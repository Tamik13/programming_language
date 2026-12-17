#ifndef _READ_H
#define _READ_H

#include "../../include/common/bin_tree.h"
#include "../../include/common/symbol_table.h"

node_s*      parser        (text_info_s* text_info);
error_code_e text_info_init(text_info_s* text_info, const char* const name);
ssize_t      read_to_buffer(const char* const file_name, char** buffer);
error_code_e syntax_error  (token_s* cur_token, const char* const message);

bool is_str_equal(const char* const first_str, const char* const second_str);

#endif
