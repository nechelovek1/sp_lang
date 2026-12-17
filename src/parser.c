#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <assert.h>
#include <string.h>

#include "calc_tree.h"
#include "nametables.h"

#include "parser.h"

int tokenize(tokens_array_t* arr, const char* str, size_t str_size)
{
    assert(arr);
    assert(str);

    const char* sptr = str;
    arr->size = 0;
    arr->capacity = str_size + 1;

    arr->tokens = (token_t*) calloc(arr->capacity, sizeof(token_t));
    if (arr->tokens == NULL) {
        return -1;
    }
    
    while(sptr - str < str_size) {

        if (isspace(*sptr)) {
            sptr++;
        } else if (isalpha(*sptr)) {
            arr->tokens[arr->size] = tokenize_name(&sptr, &arr->size);
            arr->size++;
        } else if (isdigit(*sptr)) {
            arr->tokens[arr->size] = tokenize_number(&sptr, &arr->size);   
            arr->size++;
        }else switch(*sptr) {
            case '=': 
                arr->tokens[arr->size] = tokenize_char(&sptr, &arr->size, TOKEN_OP_ASSIGN);
                arr->size++;
                break;
            case '*':
                arr->tokens[arr->size] = tokenize_char(&sptr, &arr->size, TOKEN_OP_MUL);
                arr->size++;
                break;
            case '/':
                arr->tokens[arr->size] = tokenize_char(&sptr, &arr->size, TOKEN_OP_DIV);
                arr->size++;
                break;
            case '(':
                arr->tokens[arr->size] = tokenize_char(&sptr, &arr->size, TOKEN_OP_OBR);
                arr->size++;
                break;
            case ')':
                arr->tokens[arr->size] = tokenize_char(&sptr, &arr->size, TOKEN_OP_CBR);
                arr->size++;
                break;
            case '+':
                arr->tokens[arr->size] = tokenize_char(&sptr, &arr->size, TOKEN_OP_ADD); 
                arr->size++;
                break;
            case '-':
                arr->tokens[arr->size] = tokenize_char(&sptr, &arr->size, TOKEN_OP_SUB); 
                arr->size++;
                break;
            case ';':
                arr->tokens[arr->size] = tokenize_char(&sptr, &arr->size, TOKEN_OP_SEMICOLON); 
                arr->size++;
                break;        
            case '{':
                arr->tokens[arr->size] = tokenize_char(&sptr, &arr->size, TOKEN_OP_BLK_BEGIN); 
                arr->size++;
                break;  
            case '}':
                arr->tokens[arr->size] = tokenize_char(&sptr, &arr->size, TOKEN_OP_BLK_END); 
                arr->size++;
                break;        
            case ',':
                arr->tokens[arr->size] = tokenize_char(&sptr, &arr->size, TOKEN_OP_COMMA); 
                arr->size++;
                break;        
            default:
                fprintf(stderr, "Unknown token %c at pos %ld!\n", *sptr, sptr - str);
                return -1;
        }
    }

    arr->tokens[arr->size] = (token_t) {.type = TOKEN_END};
    arr->size++;

    return 0;
}

token_t tokenize_name(const char** sptr, size_t* tokens_size)
{
    assert(sptr);
    assert(*sptr);
    assert(tokens_size);

    size_t name_len = 0, name_capacity = 10;

    char* name = (char*) calloc(name_capacity, sizeof(char));
    assert(name);

    while (isalnum(**sptr) || **sptr == '_') {
        if (name_len + 1 == name_capacity) {
            name_capacity *= 2;
            name = (char*) realloc(name, name_capacity * sizeof(char));
            assert(name);
        }

        name[name_len] = **sptr;
        name_len++;
        (*sptr)++;
    }

    name[name_len] = '\0';

    ssize_t idx = match_keyword(name);

    if (idx >= 0) {
        free(name);
        return (token_t) {.type = TOKEN_OP, .op_val = keywords[idx].type};
    }

    //(*tokens_size)++;

    return (token_t) {.type = TOKEN_NAME, .name_val = name};
}

token_t tokenize_number(const char** sptr, size_t* tokens_size)
{
    assert(sptr);
    assert(*sptr);
    assert(tokens_size);

    int val = 0;
    while (isdigit(**sptr)) {
        val = val * 10 + **sptr - '0';
        (*sptr)++;
    }

    //(*tokens_size)++;
    return (token_t) {.type = TOKEN_NUM, .num_val = val};
}

token_t tokenize_char(const char** sptr, size_t *tokens_size, token_operator_t op_val)
{
    assert(sptr);
    assert(*sptr);

    (*sptr)++;
    //(*tokens_size)++;
    return (token_t) {.type = TOKEN_OP, .op_val = op_val};
}

ssize_t match_keyword(const char* str)
{
    assert(str);

    for (ssize_t i = 0; i < KEYWORDS_CNT; i++) {
        if (!strcmp(str, keywords[i].name)) {
            return i;
        } 
    } 

    return -1;
}

void skip_spaces(const char** sptr)
{
    assert(sptr);
    assert(*sptr);

    while(isspace(**sptr)) {
        (*sptr)++;
    }
}

void tokens_dump(const tokens_array_t* arr)
{
    for (size_t idx = 0; idx < arr->size; idx++) {
        switch(arr->tokens[idx].type) {
            case TOKEN_NAME:
                fprintf(stderr, "Name: %s\n", arr->tokens[idx].name_val);
                break;
            case TOKEN_NUM:
                fprintf(stderr, "Num: %d\n", arr->tokens[idx].num_val);
                break;
            case TOKEN_OP:
                fprintf(stderr, "OP: %d\n", arr->tokens[idx].op_val);
                break;
            case TOKEN_END:
                fprintf(stderr, "END\n");
                break;                
        }
    }
}

void tokens_free(tokens_array_t* arr)
{
    assert(arr);
    assert(arr->tokens);

    for (size_t i = 0; i < arr->size; i++) {
        if (arr->tokens[i].type == TOKEN_NAME) {
            assert(arr->tokens[i].name_val);
            free(arr->tokens[i].name_val);
        }
    }

    free(arr->tokens);
    arr->tokens = NULL;
    arr->capacity = 0;
    arr->size = 0;
}

calc_node_t* get_g(const token_t* tokens, funcs_array_t* funcs_arr)
{
    assert(tokens);
    assert(funcs_arr);

    const token_t** tokens_ptr = &tokens; 
    calc_node_t* val1 = NULL;

    while (true) {
        calc_node_t* val2 = get_func_decl(tokens_ptr, funcs_arr);
        if (val2 == NULL) {
            break;
        }

        val1 = _OP(val1, val2, OP_DECL);
    }

    if (_IS_TOKEN_END(*tokens_ptr)) {
        return val1;
    }

    if (val1 != NULL) {
        free(val1);
    }

    return NULL;
}

calc_node_t* get_expression(const token_t** tokens_ptr, funcs_array_t* funcs_arr, vars_array_t* vars_arr)
{
    assert(tokens_ptr);
    assert(*tokens_ptr);
    assert(vars_arr);

    calc_node_t* val1 = get_term(tokens_ptr, funcs_arr, vars_arr);
    if (val1 == NULL) {
        return NULL;
    }    

    while (_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_ADD) || 
           _IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_SUB)) {
        token_operator_t op = (*tokens_ptr)->op_val;
        PARSER_LOG("Expr: Found operator <%s>\n", _OP_NAME(op));
        (*tokens_ptr)++;

        calc_node_t* val2 = get_term(tokens_ptr, funcs_arr, vars_arr);
        if (val2 == NULL) {
            calc_node_free(val1);
            return NULL;
        }
        
        if (op == TOKEN_OP_ADD) {
            val1 = _OP(val1, val2, OP_ADD);
        } else {
            val1 = _OP(val1, val2, OP_SUB);
        }
    }

    return val1;
}

calc_node_t* get_term(const token_t** tokens_ptr, funcs_array_t* funcs_arr, vars_array_t* vars_arr)
{
    calc_node_t* val1 = get_p(tokens_ptr, funcs_arr, vars_arr);
    if (val1 == NULL) {
        return NULL;
    }    

    while (_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_MUL) || 
           _IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_DIV)) {
        token_operator_t op = (*tokens_ptr)->op_val;
        PARSER_LOG("Term: Found operator <%s>\n", _OP_NAME(op));
        (*tokens_ptr)++;

        calc_node_t* val2 = get_p(tokens_ptr, funcs_arr, vars_arr);
        if (val2 == NULL) {
            calc_node_free(val1);
            return NULL;
        }

        if (op == TOKEN_OP_MUL) {
            val1 = _OP(val1, val2, OP_MUL);
        } else {
            val1 = _OP(val1, val2, OP_DIV);
        }
    }

    return val1;   
}

calc_node_t* get_p(const token_t** tokens_ptr, funcs_array_t* funcs_arr, vars_array_t* vars_arr)
{
    assert(tokens_ptr);
    assert(*tokens_ptr);
    assert(vars_arr);

    calc_node_t* val = NULL;
    if (_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_OBR)) {
        PARSER_LOG("P: Found operator <%s>\n", _OP_NAME(TOKEN_OP_OBR));
        (*tokens_ptr)++;
        val = get_expression(tokens_ptr, funcs_arr, vars_arr);

        if (_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_CBR)) {
            PARSER_LOG("P: Found operator <%s>\n", _OP_NAME(TOKEN_OP_CBR));
            (*tokens_ptr)++;
        } else {
            calc_node_free(val);
            return NULL;
        }
    } else if (_IS_TOKEN_NUM(*tokens_ptr) || _IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_ADD) || _IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_SUB)) {
        val = get_number(tokens_ptr);
    } else if (_IS_TOKEN_NAME(*tokens_ptr) && _IS_TOKEN_OP_VAL(*tokens_ptr + 1, TOKEN_OP_OBR)) {
        val = get_func_call(tokens_ptr, funcs_arr, vars_arr);
    } else {
        val = get_variable(tokens_ptr, vars_arr);
    }

    return val;
}

calc_node_t* get_number(const token_t** tokens_ptr)
{
    assert(tokens_ptr);
    assert(*tokens_ptr);

    int val = 1;

    if (_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_ADD)) {
        PARSER_LOG("Num: Found operator <%s>\n", _OP_NAME(TOKEN_OP_ADD));

        (*tokens_ptr)++;
    } else if (_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_SUB)) {
        PARSER_LOG("Num: Found operator <%s>\n", _OP_NAME(TOKEN_OP_SUB));

        val = -1;
        (*tokens_ptr)++;
    }

    if (!_IS_TOKEN_NUM(*tokens_ptr)) {
        return NULL;
    }

    PARSER_LOG("Num: Found number <%d>\n", (*tokens_ptr)->num_val);

    val *= (*tokens_ptr)->num_val;
    (*tokens_ptr)++;
    return _CONST(val);
}

calc_node_t* get_variable(const token_t** tokens_ptr, vars_array_t* vars_arr)
{
    assert(tokens_ptr);
    assert(*tokens_ptr);
    assert(vars_arr);

    if (!_IS_TOKEN_NAME(*tokens_ptr)) {
        return NULL;
    }

    PARSER_LOG("V: Found name: %s\n", (*tokens_ptr)->name_val);

    ssize_t var_idx = find_variable(vars_arr, (*tokens_ptr)->name_val);
    if (var_idx < 0) {
        PARSER_LOG("VAR: Error: no previous declaration of %s\n", (*tokens_ptr)->name_val);
        return NULL;
    }

    (*tokens_ptr)++;

    return _VAR(var_idx);
}

calc_node_t* get_assignment(const token_t** tokens_ptr, funcs_array_t* funcs_arr, vars_array_t* vars_arr)
{
    assert(tokens_ptr);
    assert(*tokens_ptr);
    assert(vars_arr);

    calc_node_t* val1 = get_variable(tokens_ptr, vars_arr);
    if (val1 == NULL) {
        return NULL;
    }    

    if (!_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_ASSIGN)) {
        calc_node_free(val1);
        return NULL;
    } else {
        PARSER_LOG("Ass: Found operator <%s>\n", _OP_NAME(TOKEN_OP_ASSIGN));
        (*tokens_ptr)++;
    }

    calc_node_t* val2 = get_expression(tokens_ptr, funcs_arr, vars_arr);
    if (val2 == NULL) {
        calc_node_free(val1);
        return NULL;
    }    

    return _OP(val1, val2, OP_ASSIGN);
}

calc_node_t* get_if(const token_t** tokens_ptr, funcs_array_t* funcs_arr, vars_array_t* vars_arr)
{
    assert(tokens_ptr);
    assert(*tokens_ptr);
    assert(vars_arr);

    // if (!_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_IF)) {
    //     return NULL;
    // }

    // (*tokens_ptr)++;
    
    calc_node_t* expr = NULL;
    calc_node_t* op = NULL;
    if (!_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_OBR)) {
        return NULL;
    }

    PARSER_LOG("IF: Found operator <%s>\n", _OP_NAME(TOKEN_OP_OBR));
    (*tokens_ptr)++;

    expr = get_expression(tokens_ptr, funcs_arr, vars_arr);
    if (expr == NULL) {
        return NULL;
    }

    if (!_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_CBR)) {
        calc_node_free(expr);
        return NULL;
    }

    PARSER_LOG("IF: Found operator <%s>\n", _OP_NAME(TOKEN_OP_CBR));
    (*tokens_ptr)++;

    if (_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_BLK_BEGIN)) {
        op = get_block(tokens_ptr, funcs_arr, vars_arr);

        if (op == NULL) {
            calc_node_free(expr);
            return NULL;
        }

        return _OP(expr, op, OP_IF);
    }
    
    op = get_operator(tokens_ptr, funcs_arr, vars_arr);

    if (op == NULL) {
        calc_node_free(op);
        return NULL;
    }

    return _OP(expr, _OP(NULL, op, OP_OP), OP_IF);
}

calc_node_t* get_operator(const token_t** tokens_ptr, funcs_array_t* funcs_arr, vars_array_t* vars_arr)
{
    assert(tokens_ptr);
    assert(*tokens_ptr);
    assert(vars_arr);

    calc_node_t* op = NULL;

    if (_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_IF)) {
        PARSER_LOG("OP: Found operator <%s>\n", _OP_NAME(TOKEN_OP_IF));
        (*tokens_ptr)++;

        return get_if(tokens_ptr, funcs_arr, vars_arr);
    } else if (_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_VAR_DECL)) {
        PARSER_LOG("OP: Found operator <%s>\n", _OP_NAME(TOKEN_OP_VAR_DECL));
        (*tokens_ptr)++;

        op = get_declaration(tokens_ptr, funcs_arr, vars_arr);
    } else if (_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_RETURN)) {
        PARSER_LOG("OP: Found operator <%s>\n", _OP_NAME(TOKEN_OP_RETURN));
        (*tokens_ptr)++;        

        op = get_return(tokens_ptr, funcs_arr, vars_arr);
    } else if (_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_IN)) {
        PARSER_LOG("OP: Found operator <%s>\n", _OP_NAME(TOKEN_OP_IN));
        (*tokens_ptr)++;        

        op = get_in(tokens_ptr, vars_arr);
    } else if (_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_OUT)) {
        PARSER_LOG("OP: Found operator <%s>\n", _OP_NAME(TOKEN_OP_OUT));
        (*tokens_ptr)++;        

        op = get_out(tokens_ptr, funcs_arr, vars_arr);
    } else if (_IS_TOKEN_NAME(*tokens_ptr) && _IS_TOKEN_OP_VAL(*tokens_ptr + 1, TOKEN_OP_OBR)) {
        op = get_func_call(tokens_ptr, funcs_arr, vars_arr);
    } else{
        op = get_assignment(tokens_ptr, funcs_arr, vars_arr);
    }
    
    if (op == NULL) {
        return NULL;
    }

    if (_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_SEMICOLON)) {
        PARSER_LOG("OP: Found operator <%s>\n", _OP_NAME(TOKEN_OP_SEMICOLON));
        (*tokens_ptr)++;

        return op;
    }

    calc_node_free(op);
    return NULL;
}

calc_node_t* get_declaration(const token_t** tokens_ptr, funcs_array_t* funcs_arr, vars_array_t* vars_arr)
{
    assert(tokens_ptr);
    assert(*tokens_ptr);
    assert(vars_arr);

    if (!_IS_TOKEN_NAME(*tokens_ptr)) {
        return NULL;
    }

    ssize_t var_idx = add_variable(vars_arr, (*tokens_ptr)->name_val);
    if (var_idx < 0) {
        PARSER_LOG("DECL: Error: repeat declaration of var %s\n", (*tokens_ptr)->name_val);
        return NULL;
    }

    return get_assignment(tokens_ptr, funcs_arr, vars_arr);
}

calc_node_t* get_block(const token_t** tokens_ptr, funcs_array_t* funcs_arr, vars_array_t* vars_arr)
{
    assert(tokens_ptr);
    assert(*tokens_ptr);
    assert(vars_arr);

    if (!_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_BLK_BEGIN)) {
        return NULL;
    }

    PARSER_LOG("OP: Found operator <%s>\n", _OP_NAME(TOKEN_OP_BLK_BEGIN));
    (*tokens_ptr)++;

    calc_node_t* op1 = NULL;
    while (true) {
        calc_node_t* op2 = get_operator(tokens_ptr, funcs_arr, vars_arr);
        if (op2 == NULL) {
            break;
        }

        op1 = _OP(op1, op2, OP_OP);
    }

    if (_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_BLK_END)) {
        PARSER_LOG("OP: Found operator <%s>\n", _OP_NAME(TOKEN_OP_BLK_END));

        (*tokens_ptr)++;
        return op1;
    } 

    if (op1 != NULL) {
        calc_node_free(op1);
    }

    return NULL;
}

calc_node_t* get_return(const token_t** tokens_ptr, funcs_array_t* funcs_arr, vars_array_t* vars_arr)
{
    assert(tokens_ptr);
    assert(*tokens_ptr);
    assert(vars_arr);

    calc_node_t* expr = get_expression(tokens_ptr, funcs_arr, vars_arr);
    if (expr == NULL) {
        return NULL;
    }

    return _OP(expr, NULL, OP_RETURN);
}

//TODO нужно добавить проверку совпадения имён переменных внутри функции и имён функций

calc_node_t* get_func_decl(const token_t** tokens_ptr, funcs_array_t* funcs_arr)
{
    assert(tokens_ptr);
    assert(*tokens_ptr);
    assert(funcs_arr);

    if (!_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_FUNC_DECL)) {
        return NULL;
    }
    PARSER_LOG("FUNC_DECL: Found operator <%s>\n", _OP_NAME(TOKEN_OP_FUNC_DECL));
    (*tokens_ptr)++;

    if (!_IS_TOKEN_NAME(*tokens_ptr)) {
        PARSER_LOG("FUNC_DECL: Error: Missing name of function\n");
        return NULL;
    }
    PARSER_LOG("FUNC_DECL: Found name: %s\n", (*tokens_ptr)->name_val);
    
    ssize_t func_idx = functions_add(funcs_arr, (*tokens_ptr)->name_val);
    if (func_idx < 0) {
        PARSER_LOG("DECL: Error: repeat declaration of func %s\n", (*tokens_ptr)->name_val);
        return NULL;
    }
    (*tokens_ptr)++;
    //TODO сделать нормальное объявление для сохранения номера функции в таблице
    calc_node_t* name = _VAR(func_idx);

    //Разбор параметров функции
    if (!_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_OBR)) {
        return NULL;
    }   
    PARSER_LOG("FUNC_DECL: Found operator <%s>\n", _OP_NAME(TOKEN_OP_OBR));

    do {
        (*tokens_ptr)++;
        if (_IS_TOKEN_NAME(*tokens_ptr)) {
            ssize_t var_idx = add_variable(&funcs_arr->funcs[func_idx].local_vars, (*tokens_ptr)->name_val);
            if (var_idx < 0) {
                PARSER_LOG("DECL: Error: repeat declaration of parametr %s\n", (*tokens_ptr)->name_val);
                return NULL;
            }
            funcs_arr->funcs[func_idx].params_cnt++;
            (*tokens_ptr)++;
        }
    } while (_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_COMMA));

    if (!_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_CBR)) {
        return NULL;
    }   
    PARSER_LOG("FUNC_DECL: Found operator <%s>\n", _OP_NAME(TOKEN_OP_CBR));
    (*tokens_ptr)++;
    

    //Разбор тела функции
    if (!_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_BLK_BEGIN)) {
        return NULL;
    }
    PARSER_LOG("FUNC_DECL: Found operator <%s>\n", _OP_NAME(TOKEN_OP_BLK_BEGIN));
    (*tokens_ptr)++;    

    calc_node_t* op1 = NULL;
    operation_t last_op = OP_ADD; 
    while (true) {
        calc_node_t* op2 = get_operator(tokens_ptr, funcs_arr, &funcs_arr->funcs[func_idx].local_vars);
        if (op2 == NULL) {
            break;
        }
        last_op = op2->op_val;
        op1 = _OP(op1, op2, OP_OP);
    }

    if (op1 == NULL) {
        return NULL;
    }

    if (last_op != OP_RETURN) {
        PARSER_LOG("FUNC_DECL: Error: Missing return in function %s", funcs_arr->funcs[func_idx].name);
        free(op1);
        return NULL;
    }

    if (!_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_BLK_END)) {
        return NULL;
    }
    PARSER_LOG("FUNC_DECL: Found operator <%s>\n", _OP_NAME(TOKEN_OP_BLK_END));
    (*tokens_ptr)++;   

    return _OP(name, op1, OP_FUNC);        
}

calc_node_t* get_in(const token_t** tokens_ptr, vars_array_t* vars_arr)
{
    assert(tokens_ptr);
    assert(*tokens_ptr);
    assert(vars_arr);

    calc_node_t* var = get_variable(tokens_ptr, vars_arr);
    if (var == NULL) {
        return NULL;
    }

    return _OP(var, NULL, OP_IN);
}

calc_node_t* get_out(const token_t** tokens_ptr, funcs_array_t* funcs_arr, vars_array_t* vars_arr)
{
    assert(tokens_ptr);
    assert(*tokens_ptr);
    assert(vars_arr);

    calc_node_t* expr = get_expression(tokens_ptr, funcs_arr, vars_arr);
    if (expr == NULL) {
        return NULL;
    }

    return _OP(expr, NULL, OP_OUT);
}

calc_node_t* get_func_call(const token_t** tokens_ptr, funcs_array_t* funcs_arr, vars_array_t* vars_arr)
{
    assert(tokens_ptr);
    assert(*tokens_ptr);
    assert(funcs_arr);
    
    if (!_IS_TOKEN_NAME(*tokens_ptr)) {
        return NULL;
    }
    PARSER_LOG("FUNC_CALL: Found name <%s>\n", (*tokens_ptr)->name_val);
    ssize_t func_idx = functions_find(funcs_arr, (*tokens_ptr)->name_val);

    if (func_idx < 0) {
        PARSER_LOG("FUNC_CALL: Error: no previous declaration of function %s\n", (*tokens_ptr)->name_val);
        return NULL;
    }
    (*tokens_ptr)++;

    calc_node_t* name = _VAR(func_idx);
    if (!_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_OBR)) {
        calc_node_free(name);
        return NULL;
    }
    PARSER_LOG("FUNC_CALL: Found operator <%s>\n", _OP_NAME(TOKEN_OP_OBR));

    size_t params_cnt = 0;
    calc_node_t* param1 = NULL;
    do {
        (*tokens_ptr)++;
        calc_node_t* param2 = get_expression(tokens_ptr, funcs_arr, vars_arr);
        if (param2 == NULL) {
            break;
        }

        param1 = _OP(param1, param2, OP_PARAM);
        params_cnt++;
    } while (_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_COMMA));

    if (params_cnt == NULL && funcs_arr->funcs[func_idx].params_cnt != 0) {
        calc_node_free(name);
        return NULL;
    }

    if (params_cnt != funcs_arr->funcs[func_idx].params_cnt) {
        calc_node_free(name);
        calc_node_free(param1);
        return NULL;
    }

    if (!_IS_TOKEN_OP_VAL(*tokens_ptr, TOKEN_OP_CBR)) {
        return NULL;
    }
    PARSER_LOG("FUNC_CALL: Found operator <%s>\n", _OP_NAME(TOKEN_OP_CBR));
    (*tokens_ptr)++; 

    return _OP(name, param1, OP_CALL);
}

void syntaxis_error(const char* expected)
{
    fprintf(stderr, "Error on position . Expected: %s\n", expected);
}