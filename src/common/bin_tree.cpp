#include <stdio.h>
#include <assert.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>

#include "../../include/common/bin_tree.h"

error_code_e bin_tree_assign(bin_tree_s* const bin_tree) {
    assert(bin_tree != NULL);

    bin_tree->count_nodes = 0;
    bin_tree->root        = NULL;

    LOG_OK("bin_tree_assign successfully");
    return SUCCESS;
}


error_code_e bin_tree_destroy(bin_tree_s* bin_tree) {
    brunch_destroy(bin_tree, bin_tree->root);
    bin_tree->count_nodes = 0;

    return SUCCESS;
}


void brunch_destroy(bin_tree_s* const bin_tree, node_s* node) {
    if (node == NULL) return;

    brunch_destroy(bin_tree, node->right);
    brunch_destroy(bin_tree, node->left);

    bin_tree_del(bin_tree, &node);

    return;
}


error_code_e bin_tree_insert(bin_tree_s* const bin_tree, node_s** const node, data_elem_u elem, elem_type_e elem_type) {
    assert(bin_tree != NULL);
    assert(node != NULL);

    SAFE_CALL( bin_tree_verify(bin_tree), );

    *node = (node_s*)calloc(1, sizeof(node_s));

    if (*node == NULL) {
        LOG_ERROR("cant calloc *node");
        return ALLOCATION_ERROR;
    }
    (*node)->type   = elem_type,
    (*node)->left   = NULL;
    (*node)->right  = NULL;

    if (elem_type == TYPE_OP) {
        (*node)->data.op = elem.op;

    } else if (elem_type == TYPE_CONST) {
        (*node)->data.konst = elem.konst;

    } else {
        (*node)->data.name = elem.name;
    }

    bin_tree->count_nodes++;

    LOG_OK("bin_tree_insert successfully elem = " BNT_MDF, elem);
    return SUCCESS;
}


void bin_tree_del(bin_tree_s* const bin_tree, node_s** const node) {
    assert(node != NULL);
    assert(bin_tree->count_nodes > 0);

    free(*node);
    *node = NULL;
    bin_tree->count_nodes--;

    return;
}


error_code_e bin_tree_verify(bin_tree_s* const bin_tree) {
    assert(bin_tree != NULL);

    ON_DBG( bin_tree_dmp(bin_tree);)

    return SUCCESS;
}


void bin_tree_dmp(bin_tree_s* const bin_tree) {
    assert(bin_tree != NULL);

    #ifdef LOG_OFF
        return;
    #endif

    if (bin_tree->count_nodes > 0) {
        bin_tree_img(bin_tree);
    }

    LOG("bin_tree %p {",               bin_tree);
    LOG("bin_tree->count_nodes = %zd", bin_tree->count_nodes);
    LOG("}");


    size_t size = 0;
    if (stat_get_size("./logs/dot/graph.svg", &size) != SUCCESS) {
        LOG_ERROR("STAT ERROR errno: %s", strerror(errno));
        return;
    }

    char* buffer = (char*)calloc(size, sizeof(char));

    int dot_file = open("./logs/dot/graph.svg", O_RDONLY);

    if (dot_file == -1) {
        LOG_ERROR("cant open dot file");
        return;
    }

    ssize_t count_read = 0;

    while ((count_read = read(dot_file, buffer, size)) > 0) {
        ssize_t new_ind = 0;

        for (ssize_t true_ind = 0; true_ind < count_read; true_ind++) {

            if (buffer[true_ind] != '\n') {
                buffer[new_ind] = buffer[true_ind];
                new_ind++;
            }
            if (true_ind >= 4 && strncmp(&buffer[true_ind - 4], "/svg>", 5) == 0) {
                break;
            }
        }
        fwrite(buffer, 1, (size_t)new_ind,  GLOBAL_LOG_FILE);
    }

    fprintf(GLOBAL_LOG_FILE, "\n");

    if (close(dot_file) == -1) {
        LOG_ERROR("CANT CLOSE dot_file");
        return;
    }

    free(buffer);
    LOG_OK("bin_tree_dmp successfully");
    return;
}


void bin_tree_img(bin_tree_s* const bin_tree) {
    assert(bin_tree != NULL);

    const char* const file_name = "./logs/dot/graph.dot";

    FILE* dot_file = fopen(file_name, "w");
    if (dot_file == NULL) {
        LOG_ERROR("cant open dot file");
        return;
    }

    if (bin_tree->count_nodes == 0) {
        LOG_OK("void bin_tree cant be convert in img");
        return;
    }

    fprintf(dot_file,   "digraph {\n"
                            "\tbgcolor=\"" BGCOLOR_HX "\";\n"
                            "\tnodesep=0.6\n"
                            "\trank_sep=1.0\n"
                            );

    dot_print_bin_tree(bin_tree->root, dot_file);

    fprintf(dot_file, "}");

    if (fclose(dot_file) == EOF) {
        LOG_ERROR("cant close dot file");
    }

    int status = system("dot -Tsvg ./logs/dot/graph.dot -o ./logs/dot/graph.svg 2>&1 "
                    "| grep -v -E 'Warning:.*(non-ASCII|libgvplugin_pango)' >&2");

    if (status == -1) {
        LOG_ERROR("status of system() = -1");
    }

    return;
}


void dot_print_bin_tree(node_s* node, FILE* dot_file) {
    dot_init_node(dot_file, node);

    if (node->left != NULL) {
        dot_init_edge(dot_file, node, node->left, RED_HX);
        dot_print_bin_tree(node->left,  dot_file);
    }

    if (node->right != NULL) {
        dot_init_edge(dot_file, node, node->right, GREEN_HX);
        dot_print_bin_tree(node->right, dot_file);
    };

}


void dot_init_node(FILE* const dot_file, const node_s* const node) {
    assert(dot_file != NULL);
    assert(node     != NULL);

    if      (node->type == TYPE_OP)      fprintf(dot_file, "\tnode%p [style=filled; shape=Mrecord;  fillcolor=\"" AQUA_HX          "\"; label= \" data: %s | type: %s\"]\n", (void*)node,  node_to_str(node), elem_type_to_string(node->type));
    else if (node->type == TYPE_CONST)   fprintf(dot_file, "\tnode%p [style=filled; shape=Mrecord;  fillcolor=\"" RED_HX           "\"; label= \" data: %s | type: %s\"]\n", (void*)node,  node_to_str(node), elem_type_to_string(node->type));
    else if (node->type == TYPE_STATE)   fprintf(dot_file, "\tnode%p [style=filled; shape=Mrecord;  fillcolor=\"" HONEY_YELLOW_HX  "\"; label= \" data: %s | type: %s\"]\n", (void*)node,  node_to_str(node), elem_type_to_string(node->type));
    else if (node->type == TYPE_KEYWORD) fprintf(dot_file, "\tnode%p [style=filled; shape=Mrecord;  fillcolor=\"" PASTEL_PURPLE_HX "\"; label= \" data: %s | type: %s\"]\n", (void*)node,  node_to_str(node), elem_type_to_string(node->type));
    else                                 fprintf(dot_file, "\tnode%p [style=filled; shape=Mrecord;  fillcolor=\"" GREEN_HX         "\"; label= \" data: %s | type: %s\"]\n", (void*)node,  node_to_str(node), elem_type_to_string(node->type));

    return;
}


void dot_init_edge(FILE* const dot_file, const node_s* const first_node, const node_s* const second_node, const char* const color) {
    assert(dot_file   != NULL);
    assert(first_node != NULL);

    fprintf(dot_file, "\tnode%p -> node%p [color=\"%s\"]\n", (void*)first_node, (void*)second_node, color);

    return;
}


char op_to_char(unsigned long hash) {

    switch (hash) {

    case OP_PLUS:
        return '+';

    case OP_MINUS:
        return '-';

    case OP_MUL:
        return '*';

    case OP_DIV:
        return '/';

    case OP_SIN:
        return 's';

    case OP_COS:
        return 'c';

    default:
        return '\0';
    }
}


const char* elem_type_to_string(elem_type_e elem_type) {

    switch (elem_type) {

        case TYPE_OP:
            return "operation";

        case TYPE_VAR:
            return "var";

        case TYPE_CONST:
            return "const";

        case TYPE_STATE:
            return "state";

        case TYPE_KEYWORD:
            return "keyword";

        case TYPE_PARAM:
            return "param";

        case TYPE_FUN:
            return "fun";

        case NAT:
        default:
            LOG_ERROR("Incorrect param");
            return NULL;
    }
}


ssize_t count_nodes(node_s* node) {
    if (node == NULL) {
        return 0;
    }

    return count_nodes(node->left) + count_nodes(node->right) + 1;
}

const char* node_to_str(const node_s* const node) {
    assert(node != NULL);

    switch (node->type) {

        case TYPE_KEYWORD:
            switch (node->data.keyword) {

                case IF_K:
                    return "if";

                case WHILE_K:
                    return "while";

                case INIT_K:
                    return "init";

                case DEF_K:
                    return "def";

                case RET_K:
                    return "return";

                case OUT_K:
                    return "print";

                case IN_K:
                    return "input";

                case SQRT_K:
                    return "sqrt";

                default:
                    LOG_ERROR("incorrect switch");
                    return NULL;
            }

        case TYPE_OP:
            switch (node->data.op) {

                case OP_MUL:
                    return "*";

                case OP_PLUS:
                    return "+";

                case OP_MINUS:
                    return "-";

                case OP_DIV:
                    return "/";

                case OP_COS:
                    return "cos";

                case OP_SIN:
                    return "sin";

                case OP_EQU:
                    return "=";

                default:
                    LOG_ERROR("incorrect switch");
                    return NULL;
            }

        case TYPE_CONST: {
            const size_t MAX_STR_NUM_SIZE = 100;
            char* str_num = (char*)calloc(MAX_STR_NUM_SIZE, sizeof(char));
            snprintf(str_num, MAX_STR_NUM_SIZE, "%lg", node->data.konst);

            return str_num;
        }

        case TYPE_STATE:
            return ";";

        case TYPE_VAR:
            return node->data.name;

        case TYPE_PARAM:
            return node->data.name;

        case TYPE_FUN:
            return node->data.name;

        case NAT:
        default:
            LOG_ERROR("incorrect switch");
            return NULL;
    }
}


