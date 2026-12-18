#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "parser.h"
#include "nametables.h"
#include "calc_tree.h"
#include "compile.h"

size_t get_file_size(FILE* fp) {
    struct stat file_stat;
    fstat(fileno(fp), &file_stat);
    return (size_t) file_stat.st_size;
}

int main(int argc, const char* argv[])
{
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <input_filename> <output_filename\n", argv[0]);
        return -1;
    }

    FILE* input_file = NULL;
    if ((input_file = fopen(argv[1], "r")) == NULL) {
        fprintf(stderr, "Failed to open %s\n", argv[1]);
        return -1;
    }

    size_t program_str_size = get_file_size(input_file);
    char* program_str = (char*) calloc(program_str_size + 1, sizeof(char));
    if (program_str == NULL) {
        fprintf(stderr, "Failed to alloc memory\n");
        fclose(input_file);
        return -1;
    }
    fread(program_str, sizeof(char), program_str_size, input_file);
    fclose(input_file);

    funcs_array_t funcs = (funcs_array_t) {};
    functions_create(&funcs, 10);
    tokens_array_t tokens_arr = (tokens_array_t){};
    tokenize(&tokens_arr, program_str, program_str_size);

    tokens_dump(&tokens_arr);
    calc_node_t* root = get_g(tokens_arr.tokens, &funcs);
    
    FILE* output_file = NULL;
    if ((output_file = fopen(argv[2], "w")) == NULL) {
        fprintf(stderr, "Failed to open %s\n", argv[2]);
        tokens_free(&tokens_arr);
        functions_free(&funcs);
        calc_node_free(root);
        free(program_str);
        return -1;
    }

    calc_tree_dump_graph(root, &funcs);

    compile_ctx_t ctx = (compile_ctx_t) {&funcs};

    unsigned int if_num = 0;
    //compile_decl(output_file, root, &funcs, &if_num);
    compile_program(output_file, root, &ctx);
    fclose(output_file);

    tokens_free(&tokens_arr);
    functions_free(&funcs);
    calc_node_free(root);
    free(program_str);

    return 0;
}