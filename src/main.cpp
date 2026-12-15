#include <stdlib.h>

#include "../include/common/create_node.h"
#include "../include/frontend/parser.h"
#include "../include/frontend/write.h"
#include "../include/frontend/lexer.h"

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

    bin_tree_s op_tree  = {};
    op_tree.root        = parser(&text_info);
    op_tree.count_nodes = count_nodes(op_tree.root);


    bin_tree_dmp(&op_tree);

    print_postorder(stderr, op_tree.root);

    free(text_info.string);
    free(text_info.token_arr);
    SAFE_CALL( log_end(), )
    return 0;
}
