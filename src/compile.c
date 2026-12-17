#include <stdlib.h>
#include <assert.h>

#include "compile.h"
#include "calc_tree.h"

compile_err_t compile_const(FILE* fp, calc_node_t* node)
{
    assert(fp);
    assert(node);
    assert(node->type == TYPE_CONST);

    fprintf(fp, "PUSH %d\n", node->const_val);

    return COMPILE_OK;
}

compile_err_t compile_var_l(FILE* fp, calc_node_t* node, vars_array_t* vars)
{
    assert(fp);
    assert(node);
    assert(node->type == TYPE_VAR);

    int idx = node->var_idx;
    fprintf(fp, "POP [BX+%d] ;%s\n", idx + 2, vars->vars[idx]);

    return COMPILE_OK;
}

compile_err_t compile_var_r(FILE* fp, calc_node_t* node, vars_array_t* vars)
{
    assert(fp);
    assert(node);
    assert(node->type == TYPE_VAR);

    int idx = node->var_idx;
    fprintf(fp, "PUSH [BX+%d] ;%s\n", idx + 2, vars->vars[idx]);

    return COMPILE_OK;
}


//TODO обработка ошибок
compile_err_t compile_expr(FILE* fp, calc_node_t* node, vars_array_t* vars)
{
    assert(fp);
    assert(node);

    switch(node->type) {
        case TYPE_CONST:
            compile_const(fp, node);
            break;
        case TYPE_VAR:
            compile_var_r(fp, node, vars);
            break;
        case TYPE_OP:
            if (operations[node->op_val].binary) {
                compile_expr(fp, node->right, vars);
                compile_expr(fp, node->left, vars);
            }
            switch (node->op_val) {
                case OP_ADD:
                    fprintf(fp, "ADD\n");
                    break;       
                case OP_SUB:
                    fprintf(fp, "SUB\n");  
                    break;
                case OP_MUL:
                    fprintf(fp, "MUL\n");
                    break;
                case OP_DIV:
                    fprintf(fp, "DIV\n");
                    break;
            }
    }

    return COMPILE_OK;
}

compile_err_t compile_in(FILE* fp, calc_node_t* node, vars_array_t* vars)
{
    assert(fp);
    assert(node);

    fprintf(fp, "IN\n");
    compile_var_l(fp, node->left, vars);

    return COMPILE_OK;
}

compile_err_t compile_out(FILE* fp, calc_node_t* node, vars_array_t* vars)
{
    assert(fp);
    assert(node);

    compile_expr(fp, node->left, vars);
    fprintf(fp, "OUT\n");

    return COMPILE_OK;
}

compile_err_t compile_assign(FILE* fp, calc_node_t* node, vars_array_t* vars)
{
    assert(fp);
    assert(node);

    compile_expr(fp, node->right, vars);
    compile_var_l(fp, node->left, vars);

    return COMPILE_OK;
}

compile_err_t compile_return(FILE* fp, calc_node_t* node, vars_array_t* vars)
{
    assert(fp);
    assert(node);

    compile_expr(fp, node->left, vars);
    fprintf(fp, "POP[BX+1] ;ret value\n");
    fprintf(fp, "PUSH[BX]\n");
    fprintf(fp, "POP BX\n");
    fprintf(fp, "RET\n");

    return COMPILE_OK;
}

compile_err_t compile_if(FILE* fp, calc_node_t* node, vars_array_t* vars, unsigned int* if_cnt) 
{
    assert(fp);
    assert(node);

    fprintf(fp, "\n");
    compile_expr(fp, node->left, vars);
    fprintf(fp, "PUSH 0\n");
    fprintf(fp, "JNE if%u_else:\n", *if_cnt);

    unsigned int cur_if_cnt = *if_cnt;
    (*if_cnt)++;

    compile_op(fp, node->right, vars, if_cnt);
    fprintf(fp, "\nif%u_else:\n", cur_if_cnt);

    return COMPILE_OK;
}

compile_err_t compile_op(FILE* fp, calc_node_t* node, vars_array_t* vars, unsigned int* if_cnt)
{
    assert(fp);
    assert(node);
    assert(vars);
    //assert(node->type == TYPE_OP && node->op_val == OP_OP);
    //assert(node->left->type == TYPE_OP);


    if (node->left != NULL) {
        compile_op(fp, node->left,  vars, if_cnt);
    }

    if (node->right == NULL || node->right->type != TYPE_OP) {
        return COMPILE_OK;
    }

    switch(node->right->op_val) {
        case OP_IF:
            compile_if(fp, node->right, vars, if_cnt);
            break;
        case OP_ASSIGN:
            compile_assign(fp, node->right, vars);
            break;
        case OP_IN:
            compile_in(fp, node->right, vars);
            break;
        case OP_OUT:
            compile_out(fp, node->right, vars);
            break;
        case OP_RETURN:
            compile_return(fp, node->right, vars);
            break;
        default:
            fprintf(stderr, "Unknown\n");
    }


    return COMPILE_OK;
}

compile_err_t compile_func(FILE* fp, calc_node_t* node, funcs_array_t* funcs, unsigned int* if_cnt)
{
    assert(fp);
    assert(node);
    assert(funcs);
    assert(if_cnt);

    int func_idx = node->left->var_idx;

    fprintf(fp, "func_%s:\n", funcs->funcs[func_idx].name);
    compile_op(fp, node->right, &funcs->funcs[func_idx].local_vars, if_cnt);
    fprintf(fp, "\n");

    return COMPILE_OK;
}

compile_err_t compile_decl(FILE* fp, calc_node_t* node, funcs_array_t* funcs, unsigned int* if_cnt)
{
    assert(fp);
    assert(node);
    assert(funcs);
    assert(if_cnt);

    if (node->left != NULL) {
        compile_decl(fp, node->left, funcs, if_cnt);
    }

    if (node->right == NULL || node->right->type != TYPE_OP) {
        return COMPILE_OK;
    }

    if (node->right->op_val == OP_FUNC) {
        compile_func(fp, node->right, funcs, if_cnt);
    }

    return COMPILE_OK;
}