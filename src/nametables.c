#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "nametables.h"

ssize_t find_variable(vars_array_t* arr, const char* name)
{
    assert(arr);
    assert(arr->vars);
    assert(name);

    for (size_t i = 0; i < arr->size; i++) {
        if (!strcmp(name, arr->vars[i].name)) {
            return i;
        }
    }

    return -1;
}

ssize_t add_variable(vars_array_t* arr, const char* name)
{
    assert(arr);
    assert(arr->vars);
    assert(name);

    for (size_t i = 0; i < arr->size; i++) {
        if (!strcmp(name, arr->vars[i].name)) {
            return -1;
        }
    }


    //TODO динамическое расширение
    //arr->vars[arr->size] = (variable_t) {};
    arr->vars[arr->size].name = strdup(name);
    arr->vars[arr->size].idx = arr->size;

    (arr->size)++;
    return (arr->size) - 1;
}

int variables_create(vars_array_t* arr, size_t init_capacity)
{
    assert(arr);

    arr->capacity = init_capacity;
    arr->size = 0;
    arr->vars = (variable_t*) calloc(init_capacity, sizeof(variable_t)); 

    if (arr->vars == NULL) {
        return -1;
    }

    return 0;
}

void variables_free(vars_array_t* arr)
{
    assert(arr);
    assert(arr->vars);

    for (size_t i = 0; i < arr->size; i++) {
        free(arr->vars[i].name);
    }

    free(arr->vars);
    (*arr) = (vars_array_t) {};
}

int functions_create(funcs_array_t* arr, size_t init_capacity)
{
    assert(arr);

    arr->capacity = init_capacity;
    arr->size = 0;
    arr->funcs = (function_t*) calloc(init_capacity, sizeof(function_t)); 

    if (arr->funcs == NULL) {
        return -1;
    }

    return 0;
}

ssize_t functions_find(funcs_array_t* arr, const char* name)
{
    assert(arr);
    assert(arr->funcs);
    assert(name);

    for (size_t i = 0; i < arr->size; i++) {
        if (!strcmp(name, arr->funcs[i].name)) {
            return i;
        }
    }

    return -1;
}

ssize_t functions_add(funcs_array_t* arr, const char* name)
{
    assert(arr);
    assert(arr->funcs);
    assert(name);

    for (size_t i = 0; i < arr->size; i++) {
        if (!strcmp(name, arr->funcs[i].name)) {
            return -1;
        }
    }

    //TODO динамическое расширение
    //TODO перенести 10 в константы
    arr->funcs[arr->size].name = strdup(name);
    arr->funcs[arr->size].idx = arr->size;
    variables_create(&arr->funcs[arr->size].local_vars, 10);

    (arr->size)++;
    return arr->size - 1;
}

void functions_free(funcs_array_t* arr)
{
    assert(arr);
    assert(arr->funcs);

    for (size_t i = 0; i < arr->size; i++) {
        free(arr->funcs[i].name);
        variables_free(&arr->funcs[i].local_vars);
    }

    free(arr->funcs);
    (*arr) = (funcs_array_t) {};
}