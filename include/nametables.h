#ifndef NAMETABLES_H
#define NAMETABLES_H

#include <stdlib.h>

typedef struct {
    char *name;
    size_t idx;
} variable_t;

typedef struct {
    variable_t* vars;
    size_t size;
    size_t capacity;
} vars_array_t;

typedef struct {
    char* name;
    size_t idx;
    size_t params_cnt;
    vars_array_t local_vars;
} function_t;

typedef struct {
    function_t* funcs;
    size_t size;
    size_t capacity;
} funcs_array_t;

int variables_create(vars_array_t* vars, size_t init_capacity);
ssize_t find_variable(vars_array_t* vars, const char* name);
ssize_t add_variable(vars_array_t* arr, const char* name);
void variables_free(vars_array_t* vars);

int functions_create(funcs_array_t* vars, size_t init_capacity);
ssize_t functions_find(funcs_array_t* vars, const char* name);
ssize_t functions_add(funcs_array_t* arr, const char* name);
void functions_free(funcs_array_t* vars);

#endif