#include <stdlib.h>
#include <assert.h>

#include "compile.h"
#include "calc_tree.h"

const char* FUNC_MAIN_NAME = "main";
const unsigned int BASE_POINTER = 20;

void fprintf_offset(FILE* fp, int offset, const char* format, ...)
{
    assert(fp); 
    assert(format);

    va_list args;
    for (int i = 0; i < offset; i++) {
        fputc('\t', fp);
    }
    fprintf(fp, format, args);
}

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
    fprintf(fp, "POP [BX+%d] ;%s\n", idx + 1, vars->vars[idx].name);

    return COMPILE_OK;
}

compile_err_t compile_var_r(FILE* fp, calc_node_t* node, vars_array_t* vars)
{
    assert(fp);
    assert(node);
    assert(node->type == TYPE_VAR);

    int idx = node->var_idx;
    fprintf(fp, "PUSH [BX+%d] ;%s\n", idx + 1, vars->vars[idx].name);

    return COMPILE_OK;
}


//TODO обработка ошибок
compile_err_t compile_expr(FILE* fp, calc_node_t* node, funcs_array_t* funcs, vars_array_t* vars, unsigned int* if_cnt, int cur_frame_size)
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
            if (node->op_val == OP_CALL) {
                compile_call(fp, node, funcs, vars, if_cnt, cur_frame_size);
                fprintf(fp, "PUSH AX\n");
                break;
            }
            compile_expr(fp, node->right, funcs, vars, if_cnt, cur_frame_size);
            compile_expr(fp, node->left, funcs, vars, if_cnt, cur_frame_size);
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

compile_err_t compile_out(FILE* fp, calc_node_t* node, funcs_array_t* funcs, vars_array_t* vars, unsigned int* if_cnt, int cur_frame_size)
{
    assert(fp);
    assert(node);

    compile_expr(fp, node->left, funcs, vars, if_cnt, cur_frame_size);
    fprintf(fp, "OUT\n");

    return COMPILE_OK;
}

compile_err_t compile_assign(FILE* fp, calc_node_t* node, funcs_array_t* funcs, vars_array_t* vars, unsigned int* if_cnt, int cur_frame_size)
{
    assert(fp);
    assert(node);

    compile_expr(fp, node->right, funcs, vars, if_cnt, cur_frame_size);
    compile_var_l(fp, node->left, vars);

    return COMPILE_OK;
}

compile_err_t compile_return(FILE* fp, calc_node_t* node, funcs_array_t* funcs, vars_array_t* vars, unsigned int* if_cnt, int cur_frame_size)
{
    assert(fp);
    assert(node);

    compile_expr(fp, node->left, funcs, vars, if_cnt, cur_frame_size);
    fprintf(fp, "POP AX ;ret value\n");
    fprintf(fp, "PUSH[BX+%d]\n", cur_frame_size - 1);
    fprintf(fp, "POP BX\n");
    fprintf(fp, "RET\n");

    return COMPILE_OK;
}

compile_err_t compile_if(FILE* fp, calc_node_t* node, funcs_array_t* funcs, vars_array_t* vars, unsigned int* if_cnt, int cur_frame_size)
{
    assert(fp);
    assert(node);
    assert(funcs);
    assert(vars);
    assert(if_cnt);

    fprintf(fp, "\n;if%u\n", *if_cnt);
    compile_expr(fp, node->left, funcs, vars, if_cnt, cur_frame_size);
    fprintf(fp, "PUSH 0\n");
    fprintf(fp, "JNE if%u_endif:\n", *if_cnt);

    unsigned int cur_if_cnt = *if_cnt;
    (*if_cnt)++;

    compile_op(fp, node->right, funcs, vars, if_cnt, cur_frame_size);
    fprintf(fp, "if%u_endif:\n\n", cur_if_cnt);

    return COMPILE_OK;
}

compile_err_t compile_op(FILE* fp, calc_node_t* node, funcs_array_t* funcs, vars_array_t* vars, unsigned int* if_cnt, int cur_frame_size)
{
    assert(fp);
    assert(node);
    assert(funcs);
    assert(vars);
    assert(if_cnt);

    if (node->left != NULL) {
        compile_op(fp, node->left, funcs, vars, if_cnt, cur_frame_size);
    }

    if (node->right == NULL || node->right->type != TYPE_OP) {
        return COMPILE_OK;
    }

    switch(node->right->op_val) {
        case OP_IF:
            compile_if(fp, node->right, funcs, vars, if_cnt, cur_frame_size);
            break;
        case OP_ASSIGN:
            compile_assign(fp, node->right, funcs, vars, if_cnt, cur_frame_size);
            break;
        case OP_IN:
            compile_in(fp, node->right, vars);
            break;
        case OP_OUT:
            compile_out(fp, node->right, funcs, vars, if_cnt, cur_frame_size);
            break;
        case OP_RETURN:
            compile_return(fp, node->right, funcs, vars, if_cnt, cur_frame_size);
            break;
        case OP_CALL:
            compile_call(fp, node->right, funcs, vars, if_cnt, cur_frame_size);
            break;
        default:
            fprintf(stderr, "Unknown\n");
    }
    fputc('\n', fp);

    return COMPILE_OK;
}

compile_err_t compile_func(FILE* fp, calc_node_t* node, funcs_array_t* funcs, unsigned int* if_cnt)
{
    assert(fp);
    assert(node);
    assert(funcs);
    assert(if_cnt);

    int func_idx = node->left->var_idx;
    int frame_size = funcs->funcs[func_idx].local_vars.size + 1;

    fprintf(fp, "func_%s:\n", funcs->funcs[func_idx].name);
    fprintf(fp, "cur frame size %u\n", frame_size);
    compile_op(fp, node->right, funcs, &funcs->funcs[func_idx].local_vars, if_cnt, frame_size);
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

compile_err_t compile_call(FILE* fp, calc_node_t* node, funcs_array_t* funcs, vars_array_t* vars, unsigned int* if_cnt, int cur_frame_size)
{
    assert(fp);
    assert(node);
    assert(funcs);
    assert(if_cnt);

    int func_idx = node->left->var_idx;
    int params_cnt = funcs->funcs[func_idx].params_cnt;
    int vars_cnt = funcs->funcs[func_idx].local_vars.size;
    
    calc_node_t* param = node->right;
    int cnt = params_cnt;
    while (cnt > 0 && param != NULL) {
        if (param->type != TYPE_OP || param->op_val != OP_PARAM) {
            return COMPILE_OK; //TODO добавить код ошибки
        }
        if (param->right == NULL) {
            return COMPILE_OK; // TODO код ошибки
        }
        compile_expr(fp, param->right, funcs, vars, if_cnt, cur_frame_size);
        cnt--;
        param = param->left;
    }

    if (param != NULL || cnt > 0) {
        return COMPILE_OK; //TODO код ошибки
    }

    for (int i = 0; i < params_cnt; i++) {
        fprintf(fp, "POP [BX+%d] ;param %s\n", cur_frame_size + i + 1, funcs->funcs[func_idx].local_vars.vars[i].name);
    }

    fprintf(fp, "PUSH BX\n");
    fprintf(fp, "PUSH BX\n");
    fprintf(fp, "PUSH %d\n", cur_frame_size);
    fprintf(fp, "ADD\n");
    fprintf(fp, "POP BX\n");
    fprintf(fp, "POP [BX]\n");
    fprintf(fp, "CALL func_%s:\n", funcs->funcs[func_idx].name);

    return COMPILE_OK; 
}

compile_err_t compile_program(FILE* fp, calc_node_t* root, compile_ctx_t* ctx)
{
    assert(fp);
    assert(root);
    assert(ctx);
    assert(ctx->funcs);

    if (functions_find(ctx->funcs, FUNC_MAIN_NAME) < 0) {
        return COMPILE_NO_MAIN;
    }

    if (root->type != TYPE_OP && root->op_val != OP_DECL) {
        return COMPILE_BROKEN_TREE;
    }

    fprintf(fp, ";programm_start\n");
    fprintf(fp, "PUSH %u\n", BASE_POINTER);
    fprintf(fp, "POP BX\n");
    fprintf(fp, "CALL func_%s:\n", FUNC_MAIN_NAME);
    fprintf(fp, "HLT\n\n");

    return compile_decl(fp, root, ctx->funcs, &ctx->if_cnt);
}