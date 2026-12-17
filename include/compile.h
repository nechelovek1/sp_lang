#ifndef COMPILE_H
#define COMPILE_H

#include <stdlib.h>
#include <stdio.h>

#include "nametables.h"

#include "calc_tree.h"

typedef enum {
    COMPILE_OK
} compile_err_t;

compile_err_t compile_const(FILE* fp, calc_node_t* node);
compile_err_t compile_var_l(FILE* fp, calc_node_t* node, vars_array_t* vars);
compile_err_t compile_var_r(FILE* fp, calc_node_t* node, vars_array_t* vars);
compile_err_t compile_expr(FILE* fp, calc_node_t* node, vars_array_t* vars);
compile_err_t compile_assign(FILE* fp, calc_node_t* node, vars_array_t* vars);
compile_err_t compile_in(FILE* fp, calc_node_t* node, vars_array_t* vars);
compile_err_t compile_out(FILE* fp, calc_node_t* node, vars_array_t* vars);
compile_err_t compile_return(FILE* fp, calc_node_t* node, vars_array_t* vars);
compile_err_t compile_op(FILE* fp, calc_node_t* node, vars_array_t* vars, unsigned int* if_cnt);
compile_err_t compile_if(FILE* fp, calc_node_t* node, vars_array_t* vars, unsigned int* if_cnt);
compile_err_t compile_func(FILE* fp, calc_node_t* node, funcs_array_t* funcs, unsigned int* if_cnt);
compile_err_t compile_decl(FILE* fp, calc_node_t* node, funcs_array_t* funcs, unsigned int* if_cnt);

#endif