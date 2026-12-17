#ifndef CALC_TREE_H
#define CALC_TREE_H

#include <stdlib.h>
#include <stdbool.h>

#include "nametables.h"

const size_t MAX_NAME_LEN = 32;
const size_t MAX_CONST_CNT = 32;

typedef enum {
    TYPE_OP,
    TYPE_VAR,
    TYPE_CONST,
    TYPE_UNKNOWN
} node_type_t;

typedef enum {
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_ASSIGN,
    OP_IF,
    OP_WHILE,
    OP_OP,
    OP_RETURN,
    OP_FUNC,
    OP_DECL,
    OP_IN,
    OP_OUT,
    OP_CALL,
    OP_PARAM,
    OP_UNKNOWN,
} operation_t;

typedef enum {
    CALC_TREE_OK,
    CALC_TREE_FAILED_TO_READ,
    CALC_TREE_ALREADY_EXIST,
    CALC_TREE_CONTINUE_READ,
    CALC_TREE_BAD_ALLOC,
} calc_tree_err_t;

typedef struct {
    const char* name;
    operation_t op_code;
    bool binary;
} operation_struct_t;

typedef struct _calc_node {
    node_type_t type;
    
    struct _calc_node* left;
    struct _calc_node* right;
    operation_t op_val;
    int const_val;
    int var_idx;
} calc_node_t;

const operation_struct_t operations[] = {
    {"+",      OP_ADD,     true},
    {"-",      OP_SUB,     true},
    {"*",      OP_MUL,     true},
    {"/",      OP_DIV,     true},
    {"=",      OP_ASSIGN,  true},
    {"if",      OP_IF,      true},
    {"while",      OP_WHILE,   true},
    {"OP",      OP_OP,      true},
    {"return", OP_RETURN, true},
    {"func", OP_FUNC, true},
    {"DECL", OP_DECL, true},
    {"in", OP_IN, true},
    {"out", OP_OUT, true},
    {"CALL", OP_CALL, true},
    {"PARAM", OP_PARAM, true}
};

calc_node_t* calc_node_create_op_node(calc_node_t* left, calc_node_t* right, operation_t value);
calc_node_t* calc_node_create_const_node(int value);
calc_node_t* calc_node_create_var_node(size_t value);
calc_node_t* calc_node_copy(const calc_node_t* node);
//calc_node_t* calc_node_read_prefix(FILE* fp, variable_struct_t* varriables, size_t* size);
//node_type_t calc_node_read_data(FILE* fp, variable_struct_t* varriables, size_t* size, operation_t* op_val, double* const_val, size_t* var_idx);

operation_t find_operation(const char* name);
void calc_node_free(calc_node_t* node);
void calc_node_dump_graph(FILE* fp, calc_node_t* node, size_t* node_num, const vars_array_t* vars);
void calc_node_dump_graph_func(FILE* fp, calc_node_t* node, size_t* node_num, const funcs_array_t* funcs);
void calc_tree_dump_graph(calc_node_t* root, const funcs_array_t* funcs);

#define _CONST(x) calc_node_create_const_node(x)
#define _VAR(x) calc_node_create_var_node(x);
#define _OP(l, r, op) calc_node_create_op_node(l, r, op)

#endif