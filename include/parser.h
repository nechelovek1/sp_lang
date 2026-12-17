
#ifndef PARSER_H
#define PARSER_H

#include "calc_tree.h"

#define PARSER_DEBUG

#ifdef PARSER_DEBUG
#define PARSER_LOG(...) fprintf(stderr, __VA_ARGS__)
#else
#define PARSER_LOG(...)
#endif

#define ERROR_PTR (void*) 0xBAD

typedef enum {
    TOKEN_NUM,
    TOKEN_NAME,
    TOKEN_OP,
    TOKEN_END
} token_type_t;

typedef enum {
    TOKEN_OP_ADD,
    TOKEN_OP_SUB,
    TOKEN_OP_MUL,
    TOKEN_OP_DIV,
    TOKEN_OP_ASSIGN,
    TOKEN_OP_IF,
    TOKEN_OP_WHILE,
    TOKEN_OP_OBR,
    TOKEN_OP_CBR,
    TOKEN_OP_SEMICOLON,
    TOKEN_OP_VAR_DECL,
    TOKEN_OP_BLK_BEGIN,
    TOKEN_OP_BLK_END,
    TOKEN_OP_RETURN,
    TOKEN_OP_FUNC_DECL,
    TOKEN_OP_COMMA,
    TOKEN_OP_IN,
    TOKEN_OP_OUT,
} token_operator_t;

typedef struct {
    token_type_t type;
    token_operator_t op_val;
    int num_val;
    char* name_val;
} token_t;

typedef struct {
    token_t* tokens;
    size_t capacity;
    size_t size;
} tokens_array_t;

typedef struct {
    token_operator_t type;
    const char* name;
} keyword_t;

const size_t KEYWORDS_CNT = 7;

const keyword_t keywords[KEYWORDS_CNT] = {
    {TOKEN_OP_IF, "if"},
    {TOKEN_OP_WHILE, "while"},
    {TOKEN_OP_VAR_DECL, "whynot"},
    {TOKEN_OP_RETURN, "return"},
    {TOKEN_OP_FUNC_DECL, "func"},
    {TOKEN_OP_IN, "in"},
    {TOKEN_OP_OUT, "out"},
};

const keyword_t operators[] = {
    {TOKEN_OP_ADD, "+"},
    {TOKEN_OP_SUB, "-"},
    {TOKEN_OP_MUL,  "*"},
    {TOKEN_OP_DIV,  "/"},
    {TOKEN_OP_ASSIGN, "="},
    {TOKEN_OP_IF, "if"},
    {TOKEN_OP_WHILE, "while"},
    {TOKEN_OP_OBR, "("},
    {TOKEN_OP_CBR, ")"},
    {TOKEN_OP_SEMICOLON, ";"},
    {TOKEN_OP_VAR_DECL, "whynot"},
    {TOKEN_OP_BLK_BEGIN, "{"},
    {TOKEN_OP_BLK_END, "}"},
    {TOKEN_OP_RETURN, "return"},
    {TOKEN_OP_FUNC_DECL, "func"},
    {TOKEN_OP_COMMA, ","},
    {TOKEN_OP_IN, "in"},
    {TOKEN_OP_OUT, "out"},
};

int tokenize(tokens_array_t* arr, const char* str, size_t str_size);
token_t tokenize_name(const char** sptr, size_t* token_size);
token_t tokenize_number(const char** sptr, size_t* token_size);
token_t tokenize_char(const char** sptr,  size_t* token_size, token_operator_t op_val);
ssize_t match_keyword(const char* str);
void skip_spaces(const char** str);
void tokens_dump(const tokens_array_t* arr);
void tokens_free(tokens_array_t* arr);
calc_node_t* get_g(const token_t* tokens, funcs_array_t* funcs_arr);
calc_node_t* get_expression(const token_t** tokens_ptr, funcs_array_t* funcs_arr, vars_array_t* vars_arr);
calc_node_t* get_term(const token_t** tokens_ptr, funcs_array_t* funcs_arr, vars_array_t* vars_arr);
calc_node_t* get_p(const token_t** tokens_ptr, funcs_array_t* funcs_arr, vars_array_t* vars_arr);
calc_node_t* get_number(const token_t** tokens_ptr);
calc_node_t* get_variable(const token_t** tokens_ptr, vars_array_t* vars_arr);
calc_node_t* get_assignment(const token_t** tokens_ptr, funcs_array_t* funcs_arr, vars_array_t* vars_arr);
calc_node_t* get_if(const token_t** tokens_ptr, funcs_array_t* funcs_arr, vars_array_t* vars_arr);
calc_node_t* get_operator(const token_t** tokens_ptr, funcs_array_t* funcs_arr, vars_array_t* vars_arr);
calc_node_t* get_declaration(const token_t** tokens_ptr, funcs_array_t* funcs_arr, vars_array_t* vars_arr);
calc_node_t* get_block(const token_t** tokens_ptr, funcs_array_t* funcs_arr, vars_array_t* vars_arr);
calc_node_t* get_return(const token_t** tokens_ptr, funcs_array_t* funcs_arr, vars_array_t* vars_arr);
calc_node_t* get_func_decl(const token_t** tokens_ptr, funcs_array_t* funcs_arr);
calc_node_t* get_in(const token_t** tokens_ptr, vars_array_t* vars_arr);
calc_node_t* get_out(const token_t** tokens_ptr, funcs_array_t* funcs_arr, vars_array_t* vars_arr);
calc_node_t* get_func_call(const token_t** tokens_ptr, funcs_array_t* funcs_arr, vars_array_t* vars_arr);

void syntaxis_error(const char* expected);

#define _IS_TOKEN_OP_VAL(t, x) ((t)->type == TOKEN_OP && (t)->op_val == x )
#define _IS_TOKEN_OP(t) ((t)->type == TOKEN_OP)
#define _IS_TOKEN_NUM(t) ((t)->type == TOKEN_NUM)
#define _IS_TOKEN_NAME(t) ((t)->type == TOKEN_NAME)
#define _IS_TOKEN_END(t) ((t)->type == TOKEN_END)
#define _OP_NAME(x) (operators[x].name)

#endif