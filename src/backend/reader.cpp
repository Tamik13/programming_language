#include <stdio.h>
#include <assert.h>

#include "../../include/common/bin_tree.h"
#include "../../include/common/create_node.h"

void read_postorder(char* str_postorder, size_t str_size, node_s** node) {
    assert(str_postorder != NULL);
    *node = new_node(TYPE_VAR, {.name = NULL},  NULL, NULL);

    for (size_t ind = 0; ind < str_size; ind++) {

        if (str_postorder[ind] == '(') {

            if ((*node)->data.name == NULL) {
                (*node)->data.name = str_postorder;
            }

            str_postorder[ind] = '\0';

            if ((*node)->left == NULL) read_postorder(str_postorder + ind + 1, str_size - ind - 1, &(*node)->left);
            else                       read_postorder(str_postorder + ind + 1, str_size - ind - 1, &(*node)->right);

        } else if (str_postorder[ind] == ')') {

            (*node)->data.name = str_postorder;
            (*node)->type = TYPE_VAR;
            str_postorder[ind] = '\0';

            return;
        }
    }
}

void
