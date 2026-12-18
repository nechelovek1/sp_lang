#include <stdlib.h>
#include <assert.h>
#include <stdarg.h>

#include "compile.h"
#include "calc_tree.h"

const char* FUNC_MAIN_NAME = "main";
const unsigned int BASE_POINTER = 20;

void fprintf_offset(FILE* fp, int offset, const char* format, ...)
{
    assert(fp); 
    assert(format);

    for (int i = 0; i < offset; i++) {
        fputc('\t', fp);
    }

    va_list args;
    va_start(args, format);
    vfprintf(fp, format, args);
    va_end(args);
}

compile_err_t compile_const(FILE* fp, calc_node_t* node, compile_ctx_t* ctx)
{
    assert(fp);
    assert(node);
    assert(node->type == TYPE_CONST);

    fprintf_offset(fp, ctx->offset, "PUSH %d\n", node->const_val);

    return COMPILE_OK;
}

compile_err_t compile_var_l(FILE* fp, calc_node_t* node, vars_array_t* vars, compile_ctx_t* ctx)
{
    assert(fp);
    assert(node);
    assert(node->type == TYPE_VAR);

    int idx = node->var_idx;
    fprintf_offset(fp, ctx->offset, "POP [BX+%d] ;%s\n", idx + 1, vars->vars[idx].name);

    return COMPILE_OK;
}

compile_err_t compile_var_r(FILE* fp, calc_node_t* node, vars_array_t* vars, compile_ctx_t* ctx)
{
    assert(fp);
    assert(node);
    assert(node->type == TYPE_VAR);

    int idx = node->var_idx;
    fprintf_offset(fp, ctx->offset, "PUSH [BX+%d] ;%s\n", idx + 1, vars->vars[idx].name);

    return COMPILE_OK;
}


//TODO обработка ошибок
compile_err_t compile_expr(FILE* fp, calc_node_t* node, vars_array_t* vars, compile_ctx_t* ctx)
{
    assert(fp);
    assert(node);

    switch(node->type) {
        case TYPE_CONST:
            compile_const(fp, node, ctx);
            break;
        case TYPE_VAR:
            compile_var_r(fp, node, vars, ctx);
            break;
        case TYPE_OP:
            if (node->op_val == OP_CALL) {
                compile_call(fp, node, vars, ctx);
                fprintf(fp, "PUSH AX\n");
                break;
            }
            compile_expr(fp, node->right, vars, ctx);
            compile_expr(fp, node->left, vars, ctx);
            switch (node->op_val) {
                case OP_ADD:
                    fprintf_offset(fp, ctx->offset, "ADD\n");
                    break;       
                case OP_SUB:
                    fprintf_offset(fp, ctx->offset, "SUB\n");  
                    break;
                case OP_MUL:
                    fprintf_offset(fp, ctx->offset, "MUL\n");
                    break;
                case OP_DIV:
                    fprintf_offset(fp, ctx->offset, "DIV\n");
                    break;
            }
    }

    return COMPILE_OK;
}

compile_err_t compile_in(FILE* fp, calc_node_t* node, vars_array_t* vars, compile_ctx_t* ctx)
{
    assert(fp);
    assert(node);

    fprintf_offset(fp, ctx->offset, "IN\n");
    compile_var_l(fp, node->left, vars, ctx);

    return COMPILE_OK;
}

compile_err_t compile_out(FILE* fp, calc_node_t* node, vars_array_t* vars, compile_ctx_t* ctx)
{
    assert(node);
    assert(vars);

    compile_expr(fp, node->left, vars, ctx);
    fprintf_offset(fp, ctx->offset, "OUT\n");

    return COMPILE_OK;
}

compile_err_t compile_assign(FILE* fp, calc_node_t* node, vars_array_t* vars, compile_ctx_t* ctx)
{
    assert(node);
    assert(vars);

    compile_expr(fp, node->right, vars, ctx);
    compile_var_l(fp, node->left, vars, ctx);

    return COMPILE_OK;
}

compile_err_t compile_return(FILE* fp, calc_node_t* node, vars_array_t* vars, compile_ctx_t* ctx)
{
    assert(fp);
    assert(node);

    compile_expr(fp, node->left, vars, ctx);
    fprintf_offset(fp, ctx->offset,"POP AX ;ret value\n");
    fprintf_offset(fp, ctx->offset, "PUSH [BX]\n");
    fprintf_offset(fp, ctx->offset, "POP BX\n");
    fprintf_offset(fp, ctx->offset, "RET\n");

    return COMPILE_OK;
}

compile_err_t compile_if(FILE* fp, calc_node_t* node, vars_array_t* vars, compile_ctx_t* ctx)
{
    assert(node);
    assert(vars);

    fprintf_offset(fp, ctx->offset, ";if%u\n", ctx->if_cnt);
    compile_expr(fp, node->left, vars, ctx);
    fprintf_offset(fp, ctx->offset, "PUSH 0\n");
    fprintf_offset(fp, ctx->offset, "JNE if%u_endif:\n", ctx->if_cnt);

    unsigned int cur_if_cnt = ctx->if_cnt;
    ctx->if_cnt++;

    ctx->offset++;
    compile_op(fp, node->right, vars, ctx);
    ctx->offset--;
    fprintf_offset(fp, ctx->offset, "if%u_endif:\n", cur_if_cnt);

    return COMPILE_OK;
}

compile_err_t compile_op(FILE* fp, calc_node_t* node, vars_array_t* vars, compile_ctx_t* ctx)
{
    assert(node);
    assert(vars);

    if (node->left != NULL) {
        compile_op(fp, node->left, vars, ctx);
    }

    if (node->right == NULL || node->right->type != TYPE_OP) {
        return COMPILE_OK;
    }

    switch(node->right->op_val) {
        case OP_IF:
            compile_if(fp, node->right, vars, ctx);
            break;
        case OP_ASSIGN:
            compile_assign(fp, node->right, vars, ctx);
            break;
        case OP_IN:
            compile_in(fp, node->right, vars, ctx);
            break;
        case OP_OUT:
            compile_out(fp, node->right, vars, ctx);
            break;
        case OP_RETURN:
            compile_return(fp, node->right, vars, ctx);
            break;
        case OP_CALL:
            compile_call(fp, node->right, vars, ctx);
            break;
        default:
            fprintf(stderr, "Unknown\n");
    }
    fputc('\n', fp);

    return COMPILE_OK;
}

compile_err_t compile_func(FILE* fp, calc_node_t* node, compile_ctx_t* ctx)
{
    assert(fp);
    assert(node);

    int func_idx = node->left->var_idx;
    ctx->cur_frame_size = ctx->funcs->funcs[func_idx].local_vars.size + 1;

    fprintf_offset(fp, ctx->offset, "func_%s:\n", ctx->funcs->funcs[func_idx].name);
    //fprintf(fp, ";cur frame size %u\n", ctx->cur_frame_size);
    ctx->offset++;
    compile_op(fp, node->right, &ctx->funcs->funcs[func_idx].local_vars, ctx);
    ctx->offset--;

    return COMPILE_OK;
}

compile_err_t compile_decl(FILE* fp, calc_node_t* node, compile_ctx_t* ctx)
{
    assert(fp);
    assert(node);

    if (node->left != NULL) {
        compile_decl(fp, node->left, ctx);
    }

    if (node->right == NULL || node->right->type != TYPE_OP) {
        return COMPILE_OK;
    }

    if (node->right->op_val == OP_FUNC) {
        compile_func(fp, node->right, ctx);
    }

    return COMPILE_OK;
}

compile_err_t compile_call(FILE* fp, calc_node_t* node, vars_array_t* vars, compile_ctx_t* ctx)
{
    assert(fp);
    assert(node);
    assert(vars);
    assert(ctx);

    int func_idx = node->left->var_idx;
    int params_cnt = ctx->funcs->funcs[func_idx].params_cnt;
    
    calc_node_t* param = node->right;
    int cnt = params_cnt;
    while (cnt > 0 && param != NULL) {
        if (param->type != TYPE_OP || param->op_val != OP_PARAM) {
            return COMPILE_OK; //TODO добавить код ошибки
        }
        if (param->right == NULL) {
            return COMPILE_OK; // TODO код ошибки
        }
        compile_expr(fp, param->right, vars, ctx);
        cnt--;
        param = param->left;
    }

    if (param != NULL || cnt > 0) {
        return COMPILE_OK; //TODO код ошибки
    }

    for (int i = 0; i < params_cnt; i++) {
        fprintf_offset(fp, ctx->offset, "POP [BX+%d] ;param %s\n", 
            ctx->cur_frame_size + i + 1, ctx->funcs->funcs[func_idx].local_vars.vars[i].name);
    }

    fprintf_offset(fp, ctx->offset, "PUSH BX\n");
    fprintf_offset(fp, ctx->offset, "PUSH BX\n");
    fprintf_offset(fp, ctx->offset, "PUSH %d\n", ctx->cur_frame_size);
    fprintf_offset(fp, ctx->offset, "ADD\n");
    fprintf_offset(fp, ctx->offset, "POP BX\n");
    fprintf_offset(fp, ctx->offset, "POP [BX]\n");
    fprintf_offset(fp, ctx->offset, "CALL func_%s:\n", ctx->funcs->funcs[func_idx].name);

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

    return compile_decl(fp, root, ctx);
}