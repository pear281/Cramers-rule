#include <stdio.h>
#include <stdlib.h>

void printDeterminer(float *matrix, int dimensions){
    for (int i=0; i<dimensions*dimensions; i+=dimensions){
        printf("|");
        for (int j=i; j<dimensions+i; j++) printf(" %5.1f", matrix[j]);
        printf(" |\n");
    }
}

float *makeSubMatrix(float *matrix, int dimensions, int crossed_column){
    int new_dims = dimensions - 1;
    float *submatrix = malloc(new_dims * new_dims * sizeof(float));
    if (submatrix == NULL) return NULL; 
    int column;
    int subindex = 0;
    
    for (int i=dimensions; i<dimensions*dimensions; i++){
        column = i % dimensions;
        if (column != crossed_column){
            submatrix[subindex] = matrix[i];
            subindex++;
        }
    }

    return submatrix;
} 

float findDeterminer(float *matrix, int dimensions){
    if (dimensions == 1){
        return matrix[0];
    }
    else{
        short sign = 1;
        float determiner = 0;
        
        for (int i=0; i<dimensions; i++){
            float *submatrix = makeSubMatrix(matrix, dimensions, i);
            if (submatrix != NULL){
                determiner += sign * matrix[i] * findDeterminer(submatrix, dimensions - 1);
            }
            sign = -sign;
            free(submatrix);
        }

        return determiner;
    }
}

float *makeMainThing(float *matrix, int dimensions){
    float *main_thing = malloc(dimensions * dimensions * sizeof(float));
    if (main_thing == NULL) return NULL;
    int subindex = 0;
    
    for (int i=0; i<dimensions*dimensions+dimensions; i++){
        if (i % (dimensions+1) != dimensions){
            main_thing[subindex] = matrix[i];
            subindex++;
        }
    }
    
    return main_thing;
}

float *makeNotMainThing(float *matrix, int dimensions){
    float *not_main_thing = malloc(dimensions*sizeof(float));
    int k = 0;
    
    for (int i=0; i<dimensions*dimensions+dimensions; i++){
        if (i % (dimensions+1) == dimensions){
            not_main_thing[k] = matrix[i];  
            k++;
        }
    }

    return not_main_thing;
}

float findDelta(float *matrix, int dimensions, int column){
    float *main_thing = makeMainThing(matrix, dimensions);
    float *not_main_thing = makeNotMainThing(matrix, dimensions);
    int k = 0;
    
    for (int i=0; i<dimensions*dimensions; i++){
        if (i % dimensions == column){
            main_thing[i] = not_main_thing[k];
            k++;
        }
    }

    printDeterminer(main_thing, dimensions);
    float delta = findDeterminer(main_thing, 2);

    free(main_thing);
    free(not_main_thing);
    return delta;
}

float *getMatrix(int *dimensions, char path[]){
    float *matrix;
    FILE *file = fopen(path, "r");
    if (file == NULL){
        perror("Error opening file");
        return NULL;
    }
    char buffer[256];
    short rows = 0;
    
    while (fgets(buffer, sizeof(buffer), file) != NULL){
        float values[32];
        int count = 0;
        char *ptr = buffer;
        char *endptr;
     
        while (*ptr != '\0' && count < 32){
            float val = strtof(ptr, &endptr);
            if (ptr == endptr) break;
            values[count++] = val;
            ptr = endptr;
        }

        if (count == 0) continue;

        if (rows == 0){
            *dimensions = count - 1;
            matrix = malloc(count*(count-1) * sizeof(float));
        }

        if (rows >= *dimensions) break;

        for(int i=count*rows; i<count + count*rows; i++){
                matrix[i] = values[i % count];
            }
        rows++;
    }
    fclose(file);
    return matrix;
}

int main(int argc, char *argv[]){
    int dimensions;
    float *matrix = getMatrix(&dimensions, (argc == 1) ? "matrix.txt" : argv[1]);
    
    if (matrix == NULL) exit(1);
    
    float *main_thing = makeMainThing(matrix, dimensions);
    float delta_main = findDeterminer(main_thing, dimensions);
    printf("\nDELTA:\n");
    printDeterminer(main_thing, dimensions);
    printf("DELTA = %f\n", delta_main);
    free(main_thing);
    
    float *deltas = malloc(dimensions * sizeof(float));
    
    for (int i=0; i<dimensions; i++){
        printf("\nDELTA_%d:\n", i+1);
        float delta_sub = findDelta(matrix, dimensions, i);
        deltas[i] = delta_sub;
        printf("DELTA_%d = %f\n", i+1, delta_sub);
    }
    printf("\n");

    for (int i=0; i<dimensions; i++){
        printf("x_%d = %f\n", i+1, deltas[i]/delta_main);
    }
    if (argc > 2) fprintf(stderr, "WARNING: too many arguments\n");
    free(deltas);
    free(matrix);
}