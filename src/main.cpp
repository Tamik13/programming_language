#include <stdlib.h>

#include "../include/common/create_node.h"
#include "../include/frontend/parser.h"
#include "../include/frontend/write.h"
#include "../include/frontend/lexer.h"
#include "../include/backend/postorder_to_asm.h"

int main () {
    SAFE_CALL( log_start(), )

    text_info_s text_info = {};
    text_info_init(&text_info);

    text_info.str_size   = read_to_buffer("./code.txt", &text_info.string);
    text_info.cur_symbol = text_info.string;

    if (text_info.str_size == -1) {
        LOG_ERROR("cant read ./code.txt");
        return ERROR_DURING_READ;
    }

    lexical_analysis(&text_info);
    text_info.cur_token = text_info.token_arr;

    token_arr_dmp(&text_info);

    bin_tree_s op_tree  = {};
    op_tree.root        = parser(&text_info);
    op_tree.count_nodes = count_nodes(op_tree.root);


    bin_tree_dmp(&op_tree);
//
//     FILE* postorder_file = fopen("./src/postorder.txt", "w");
//
//     print_postorder(postorder_file, op_tree.root);
//
//     fclose(postorder_file);
//
//     char* str_postorder = NULL;
//     size_t str_size = read_to_buffer("./src/postorder.txt", &str_postorder);
//
//     bin_tree_s new_tree = {};
//     read_postorder(str_postorder + 1, str_size - 2, &new_tree.root);
//     new_tree.count_nodes = count_nodes(new_tree.root);
//
//
//
//     tables_s tables = {};
//     tables_init(&tables);
//
//     init_type(&new_tree, &tables, &new_tree.root);
//
//     bin_tree_dmp(&new_tree);
//
//     FILE* asm_file = fopen("./src/backend/code.asm", "w");
//
//     gen_asm(asm_file, &tables, &new_tree.root);
//
//     fclose(asm_file);

    free(text_info.string);
    free(text_info.token_arr);
    SAFE_CALL( log_end(), )
    return 0;
}
