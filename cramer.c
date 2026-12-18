#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

void printDeterminant(const double *matrix, int dimensions){
    for (int i=0; i<dimensions*dimensions; i+=dimensions){
        printf("|");
        for (int j=i; j<dimensions+i; j++) printf(" %5.1f", matrix[j]);
        printf(" |\n");
    }
}

double *makeSubMatrix(const double *matrix, int dimensions, int crossed_column){
    int new_dims = dimensions - 1;
    double *submatrix = malloc(new_dims * new_dims * sizeof(double));
    if (submatrix == NULL){
        perror("Memory allocation failed");
        exit(1);
    }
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

double findDeterminant(const double *matrix, int dimensions){
    if (dimensions == 1){
        return matrix[0];
    }
    else{
        int sign = 1;
        double Determinant = 0;
        
        for (int i=0; i<dimensions; i++){
            double *submatrix = makeSubMatrix(matrix, dimensions, i);
            
            Determinant += sign * matrix[i] * findDeterminant(submatrix, dimensions - 1);
            sign = -sign;
            free(submatrix);
        }

        return Determinant;
    }
}

double *extractCoefficientMatrix(const double *matrix, int dimensions){
    double *coeffs_matrix = malloc(dimensions * dimensions * sizeof(double));
    if (coeffs_matrix == NULL){
        perror("Memory allocation failed");
        exit(1);
    }
    int subindex = 0;
    
    for (int i=0; i<dimensions*dimensions+dimensions; i++){
        if (i % (dimensions+1) != dimensions){
            coeffs_matrix[subindex] = matrix[i];
            subindex++;
        }
    }
    
    return coeffs_matrix;
}

double *extractConstantsVector(const double *matrix, int dimensions){
    double *consts_vector = malloc(dimensions*sizeof(double));
    if (consts_vector == NULL){
        perror("Memory allocation failed");
        exit(1);
    }
    int k = 0;
    
    for (int i=0; i<dimensions*dimensions+dimensions; i++){
        if (i % (dimensions+1) == dimensions){
            consts_vector[k] = matrix[i];  
            k++;
        }
    }

    return consts_vector;
}

double findDelta(const double *matrix, int dimensions, int column){
    double *coeffs_matrix = extractCoefficientMatrix(matrix, dimensions);
    double *consts_vector = extractConstantsVector(matrix, dimensions);
    int k = 0;
    
    for (int i=0; i<dimensions*dimensions; i++){
        if (i % dimensions == column){
            coeffs_matrix[i] = consts_vector[k];
            k++;
        }
    }

    printDeterminant(coeffs_matrix, dimensions);
    double delta = findDeterminant(coeffs_matrix, dimensions);

    free(coeffs_matrix);
    free(consts_vector);
    return delta;
}

double *getMatrix(int *dimensions, char path[]){
    double *matrix = NULL;
    FILE *file = fopen(path, "r");
    if (file == NULL){
        perror("Error opening file");
        fclose(file);
        exit(1);
    }

    char buffer[256];
    int rows = 0;

    while (fgets(buffer, sizeof(buffer), file) != NULL){
        if (strchr(buffer, '\n') == NULL && !feof(file)){
            fprintf(stderr, "Error: The first line of matrix is too long (>255 chars)\n");
            fclose(file);
            exit(1);
        }
        double values[32];
        int count = 0;
        char *ptr = buffer;
        char *endptr;
     
        while (*ptr != '\0'){
            if (count > 32){
                fprintf(stderr, "Error: The matrix is too big (>32 numbers)\n");
                fclose(file);
                exit(1);
            }
            double val = strtod(ptr, &endptr);
            if (ptr == endptr){
                while (isspace((unsigned char)*ptr)) ptr++;
                if (*ptr != '\0'){
                    fprintf(stderr, "Error: Invalid character '%c' in matrix file\n", *ptr);
                    fclose(file);
                    exit(1);
                }
                else break;
            }
            values[count++] = val;
            // printf("%f,  %d\n",val, count);
            ptr = endptr;
        }

        if (count == 0) continue;

        if (rows > 0 && count != *dimensions+1){
            fprintf(stderr, "Error: The system of linear eqations is not a matrix (wrong shape)\n");
            fclose(file);
            exit(1);
        }

        if (rows == 0){
            *dimensions = count - 1;
            if (*dimensions < 1){
                fprintf(stderr, "Error: It's not a system of linear equations\n");
                fclose(file);
                exit(1);
            } 
            matrix = malloc(count*(count-1) * sizeof(double));
            if (matrix == NULL){
                perror("Memory allocation failed");
                fclose(file);
                exit(1);
            }
        }

        if (rows >= *dimensions){
            fprintf(stderr, "\nWARNING: The system is overdetermined\n\n");
            break;
        }

        for(int i=count*rows; i<count + count*rows; i++){
                matrix[i] = values[i % count];
            }
        rows++;
    }

    fclose(file);
    
    if (matrix == NULL){
        fprintf(stderr, "Error: There is no numbers in the file\n");
        exit(1);
    }

    if (rows < *dimensions){
        fprintf(stderr, "Error: There is not enough equations\n");
        exit(1);
    }

    return matrix;
}

int main(int argc, char *argv[]){
    if (argc > 2){
        fprintf(stderr, "Error: Too many arguments\n");
        exit(1);
    }
    int dimensions;
    double *matrix = getMatrix(&dimensions, (argc == 1) ? "matrix.txt" : argv[1]); 
    
    double *coeffs_matrix = extractCoefficientMatrix(matrix, dimensions);
    double delta_main = findDeterminant(coeffs_matrix, dimensions);
    if (fabs(delta_main) < 1e-9f){
        free(matrix);
        free(coeffs_matrix);
        printf("The main determinant equals zero,\nthe system doesn't have a single unique solution\n");
        return EXIT_SUCCESS;
    }
    printf("\nDELTA:\n");
    printDeterminant(coeffs_matrix, dimensions);
    printf("DELTA = %f\n", delta_main);
    free(coeffs_matrix);
    
    double *deltas = malloc(dimensions * sizeof(double));
    if (deltas == NULL) return EXIT_FAILURE;
    
    for (int i=0; i<dimensions; i++){
        printf("\nDELTA_%d:\n", i+1);
        double delta_sub = findDelta(matrix, dimensions, i);
        deltas[i] = delta_sub;
        printf("DELTA_%d = %f\n", i+1, delta_sub);
    }
    printf("\n");

    for (int i=0; i<dimensions; i++){
        printf("x_%d = %f\n", i+1, deltas[i]/delta_main);
    }
    free(deltas);
    free(matrix);
}