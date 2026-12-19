#include <stdlib.h>
#include <assert.h>

#include "../include/frontend/parser.h"
#include "../include/frontend/lexer.h"
#include "../include/common/postorder.h"

error_code_e make_postorder_file(const char* const code_file_name);

int main (int argc, char* argv[]) {
    SAFE_CALL( log_start(), )

    if (argc == 1) {
        printf(COLOR_TEXT("Argument is missing\n", RED_D));
        return INCORRECT_PARAM;
    }

    SAFE_CALL( make_postorder_file(argv[1]), );

    SAFE_CALL( log_end(), )
    return 0;
}


error_code_e make_postorder_file(const char* const code_file_name) {
    assert(code_file_name != NULL);

    text_info_s text_info = {};
    SAFE_CALL(text_info_init(&text_info, code_file_name), );

    lexical_analysis(&text_info);
    text_info.cur_token = text_info.token_arr;

    token_arr_dmp(&text_info);

    bin_tree_s op_tree  = {};
    op_tree.root        = parser(&text_info);
    op_tree.count_nodes = count_nodes(op_tree.root);

    bin_tree_dmp(&op_tree);

    FILE* postorder_file = fopen("./src/postorder.txt", "w");

    if (postorder_file == NULL) {
        LOG_ERROR("cant open postorder file");
        return ERROR_DURING_OPEN;
    }

    print_postorder(postorder_file, op_tree.root);

    fclose(postorder_file);

    free(text_info.string);
    free(text_info.token_arr);
    return SUCCESS;
}
