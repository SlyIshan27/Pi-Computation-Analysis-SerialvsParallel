#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <sys/time.h>

// Compute pi using the serial formula from the textbook
double computePi(long long n) {
    double factor = 1.0;
    double sum = 0.0;
    for (long long i = 0; i < n; i++, factor = -factor)
        sum += factor / (2 * i + 1);
    return 4.0 * sum;
}
//Main Function
int main(int argc, char *argv[]) {
    //Check command line arguments
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <input_file> [flag]\n", argv[0]);
        return 1;
    }

    char *filename = argv[1];
    //Getting print flag
    int flag = 0;
    if (argc == 3) {
        flag = atoi(argv[2]);
    }
    //Checking if file can be opened
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        perror("Error opening file");
        return 1;
    }

    long num_threads; 
    //Ignoring number of threads as this is serial version
    if (fscanf(fp, "%ld", &num_threads) != 1) {
        fprintf(stderr, "Error reading number of threads\n");
        fclose(fp);
        return 1;
    }
    //Reading iterations and computing pi, printing results if flag is set, and timing the whole process
    long long iterations;
    // clock_t start = clock();
    struct timeval start, end;
    gettimeofday(&start, NULL);
    int taskId = 1;

    while (fscanf(fp, "%lld", &iterations) == 1) {
        double pi = computePi(iterations);
        if (flag) {
            printf("Task %d computed Pi using %lld iterations, result = %.15f\n",
                   taskId, iterations, pi);
        }
        taskId++;
    }

    gettimeofday(&end, NULL);
    double totalTime = (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec)/1e6;
    printf("Total time taken = %.3f seconds\n", totalTime);

    fclose(fp);
    return 0;
}
