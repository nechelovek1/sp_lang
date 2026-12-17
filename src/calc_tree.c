#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <time.h>

#include "nametables.h"

#include "calc_tree.h"

const size_t MAX_FILENAME_LEN = 128;

calc_node_t* calc_node_create_op_node(calc_node_t* left, calc_node_t* right, operation_t value)
{
    calc_node_t *node = (calc_node_t*) calloc(1, sizeof(calc_node_t));
    if (node == NULL) {
        return node;
    }

    node->type = TYPE_OP;
    node->left = left;
    node->right = right;
    node->op_val = value;

    return node;
}

calc_node_t* calc_node_create_const_node(int value)
{
    calc_node_t *node = (calc_node_t*) calloc(1, sizeof(calc_node_t));
    if (node == NULL) {
        return node;
    }

    node->type = TYPE_CONST;
    node->const_val = value;

    return node;
}

calc_node_t* calc_node_create_var_node(size_t idx)
{
    calc_node_t *node = (calc_node_t*) calloc(1, sizeof(calc_node_t));
    if (node == NULL) {
        return node;
    }

    node->type = TYPE_VAR;
    node->var_idx = idx;

    return node;
}

calc_node_t* calc_node_copy(const calc_node_t* node)
{
    assert(node);

    if (node->type == TYPE_CONST) {
        return calc_node_create_const_node(node->const_val);
    }

    if (node->type == TYPE_VAR) {
        return calc_node_create_var_node(node->var_idx);
    }

    calc_node_t* left = NULL;
    calc_node_t* right  = NULL;

    //TODO прверка на NULL и очистка
    if (node->left != NULL) {
        left = calc_node_copy(node->left);
    }

    if (node->right != NULL) {
        right = calc_node_copy(node->right);
    }

    calc_node_t* new_node = calc_node_create_op_node(left, right, node->op_val);

    return new_node;
}

operation_t find_operation(const char* name)
{
    assert(name);

    for (size_t i = 0; i < OP_UNKNOWN; i++) {
        if (!strcmp(operations[i].name, name)) {
            return operations[i].op_code;
        }
    }
    return OP_UNKNOWN;
}

void calc_node_free(calc_node_t* node)
{
    assert(node);

    if (node->left != NULL) {
        calc_node_free(node->left);
    }

    if (node->right != NULL) {
        calc_node_free(node->right);
    }

    free(node);
}

void calc_node_dump_graph(FILE* fp, calc_node_t* node, size_t* node_num, const vars_array_t* vars)
{
    assert(fp);
    assert(node);
    assert(node_num);
    assert(vars);

    fprintf(fp, "n%lu [", *node_num);
    switch(node->type) {
        case TYPE_CONST: 
            fprintf(fp, "style=filled;fillcolor=\"#00ff00\";color=\"#013320\";");
            fprintf(fp, "label=\" {%d} \" ];\n", node->const_val);
            return;
        case TYPE_VAR:
            fprintf(fp, "style=filled;fillcolor=\"#ff8000\";color=\"#af0000\";");
            fprintf(fp, "label=\" { %s } \" ];\n", vars->vars[node->var_idx].name);
            return;  
        case TYPE_OP:
            fprintf(fp, "style=filled;fillcolor=\"#ffff00\";color=\"#ff8000\";");
            fprintf(fp, "label=\" { %s } \" ];\n", operations[node->op_val].name);
            
            size_t cur_num = *node_num;
            (*node_num)++;
            
            if (node->left != NULL) {
                size_t left_num = *node_num;
                calc_node_dump_graph(fp, node->left, node_num, vars);
                fprintf(fp, "n%lu:w->n%lu:n;\n", cur_num, left_num);
            }

            if (node->right != NULL) {
                (*node_num)++;
                size_t right_num = *node_num;
                calc_node_dump_graph(fp, node->right, node_num, vars);
                fprintf(fp, "n%lu:e->n%lu:n;\n", cur_num, right_num);
            }
    }
}

void calc_node_dump_graph_func(FILE* fp, calc_node_t* node, size_t* node_num, const funcs_array_t* funcs)
{
    assert(fp);
    assert(node);
    assert(node_num);
    assert(funcs);

    fprintf(fp, "n%lu [", *node_num);
    fprintf(fp, "style=filled;fillcolor=\"#ffff00\";color=\"#ff8000\";");
    fprintf(fp, "label=\" { %s } \" ];\n", operations[node->op_val].name);
    size_t cur_num = *node_num;
    (*node_num)++;
    switch(node->op_val) {
        case OP_DECL:
            if (node->right != NULL) {
                size_t right_num = *node_num;
                calc_node_dump_graph_func(fp, node->right, node_num, funcs);
                fprintf(fp, "n%lu:e->n%lu:n;\n", cur_num, right_num);
                (*node_num)++;
            }

            if (node->left != NULL) {
                size_t left_num = *node_num;
                calc_node_dump_graph_func(fp, node->left, node_num, funcs);
                fprintf(fp, "n%lu:w->n%lu:n;\n", cur_num, left_num);
            }
            return; 
        case OP_FUNC:
            size_t func_idx = 0;
            if (node->left != NULL && node->left->type == TYPE_VAR) {
                size_t left_num = *node_num;
                func_idx = node->left->var_idx;
                fprintf(fp, "n%lu [", left_num);
                fprintf(fp, "style=filled;fillcolor=\"#ff8000\";color=\"#af0000\";");
                fprintf(fp, "label=\" { %s } \" ];\n", funcs->funcs[func_idx].name);
                fprintf(fp, "n%lu:w->n%lu:n;\n", cur_num, left_num);
                (*node_num)++;

            }

            if (node->right != NULL) {
                size_t right_num = *node_num;
                calc_node_dump_graph(fp, node->right, node_num, &funcs->funcs[func_idx].local_vars);

                fprintf(fp, "n%lu:e->n%lu:n;\n", cur_num, right_num);
                (*node_num)++;
            }
    }
}

void calc_tree_dump_graph(calc_node_t* root, const funcs_array_t* funcs)
{
    assert(root);
    assert(funcs);

    const size_t MAX_TIME_LEN = 40;

    char graph_name[MAX_FILENAME_LEN + 1] = "";
    char image_name[MAX_FILENAME_LEN + 1] = "";
    char time_str[MAX_TIME_LEN + 1] = "";
    time_t now = time(NULL);
    struct tm *t = localtime(&now);

    int random_add = rand() % RAND_MAX;

    strftime(time_str, MAX_FILENAME_LEN, "%Y-%m-%d_%H-%M-%S.dot", t);
    snprintf(graph_name, MAX_FILENAME_LEN, "logs/%s_%d.dot", time_str, random_add);
    snprintf(image_name, MAX_FILENAME_LEN, "logs/%s_%d.png", time_str, random_add);

    FILE* fp = fopen(graph_name, "w");
    if (fp == NULL) {
        return;
    }

    fprintf(fp, "digraph {\n"
                "rankdir=TD;\n"
                "ranksep=0.8;\n"
                "splines=\"false\"\n"
                "node [shape=Mrecord; style=filled];\n");

    size_t node_num = 0;


    calc_node_dump_graph_func(fp, root, &node_num, funcs);

    fputc('}', fp);

    fclose(fp);

    const size_t MAX_COMMAND_LEN = 3 * MAX_FILENAME_LEN;
    char system_command[MAX_COMMAND_LEN + 1];
    sprintf(system_command, "dot -Tpng %s -o %s\n", graph_name, image_name);
    system(system_command);
}