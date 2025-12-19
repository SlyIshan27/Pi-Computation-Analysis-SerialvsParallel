//Includes and Libraries
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <sys/time.h>


//Structures used in the program

//Task structure
typedef struct Task {
    long long iterations;
    struct Task *next;
} Task;

//Structure for Task Queue
typedef struct {
    Task *head;
    Task *tail;
    int size;
} TaskQueue;

//Global Variables

TaskQueue queue = {NULL, NULL, 0};
//Mutexe locks for printing and queue operations
pthread_mutex_t queueMutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t printMutex = PTHREAD_MUTEX_INITIALIZER;
//Condition variable to signal worker threads
pthread_cond_t taskCond = PTHREAD_COND_INITIALIZER;
//Shutdown and print flags
bool shutdownFlag = false;
bool printOutput = false;

int totalThreads = 0;
int activeTasks = 0;

//Function Prototypes
void enqueue(TaskQueue *q, long long iterations);
long long dequeue(TaskQueue *q);
int isEmpty(TaskQueue *q);
void cleanupQueue(TaskQueue *q);
double computePi(long long n);
void *workerThread(void *arg);


//Main Function
int main(int argc, char *argv[]) {
    //Check command line arguments
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <input_file> [true|false]\n", argv[0]);
        return -1;
    }

    //Checking if print flag is set
    const char *filename = argv[1];
    if (argc >= 3 && strcmp(argv[2], "true") == 0){
        printOutput = true;
    }
    //Open input file, if not found, exit
    FILE *file = fopen(filename, "r");
    if (!file) {
        perror("fopen");
        return -1;
    }

    // Read number of threads in the first line
    if (fscanf(file, "%d", &totalThreads) != 1 || totalThreads <= 0) {
        fprintf(stderr, "Invalid number of threads.\n");
        fclose(file);
        return -1;
    }

    //Allocating memory, based off the number specified in the first line of the input file
    pthread_t *threads = malloc(totalThreads * sizeof(pthread_t));
    if (!threads) {
        perror("malloc");
        fclose(file);
        return -1;
    }
    //Creating worker threads
    for (int i = 0; i < totalThreads; i++) {
        int *id = malloc(sizeof(int));
        *id = i + 1;
        pthread_create(&threads[i], NULL, workerThread, id);
    }

    //Read tasks and put it in the task queue. Making sure to lock the queue so we don't have a race condition
    long long iterations;
    //struct timeval start, end;
    //gettimeofday(&start, NULL); Just a timer to check performance (performance analysis report)
    while (fscanf(file, "%lld", &iterations) == 1) {
        pthread_mutex_lock(&queueMutex);
        enqueue(&queue, iterations);
        pthread_cond_signal(&taskCond);
        pthread_mutex_unlock(&queueMutex);
    }
    fclose(file);

    //All tasks added; initiate shutdown
    pthread_mutex_lock(&queueMutex);
    shutdownFlag = true;
    pthread_cond_broadcast(&taskCond);
    pthread_mutex_unlock(&queueMutex);

    //Waiting for threads to finish
    for (int i = 0; i < totalThreads; i++){
        pthread_join(threads[i], NULL);
    }
    //Cleanup
    cleanupQueue(&queue); //Free any remaining tasks in the queue, and the queue itself
    free(threads); //Freeing the threads array which was dynamically allocated
    pthread_mutex_destroy(&queueMutex); //Destroying mutex locks
    pthread_mutex_destroy(&printMutex);
    pthread_cond_destroy(&taskCond);

    
    // gettimeofday(&end, NULL); for performance analysis report

    // double total_time = (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec)/1e6;
    // printf("Total time taken = %.3f seconds\n", total_time);
    return 0;
}

//Queue Functions

//function to add a task to the queue
void enqueue(TaskQueue *q, long long iterations) {
    //Allocate memory for new task
    Task *newTask = malloc(sizeof(Task));
    if (!newTask) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }
    //Set task iterations, update sizem, and next pointer
    newTask->iterations = iterations;
    newTask->next = NULL;
    if (q->tail)
        q->tail->next = newTask;
    else
        q->head = newTask;
    q->tail = newTask;
    q->size++;
}

//Function to remove a task from the queue
long long dequeue(TaskQueue *q) {
    //If queue is empty, return -1
    if (q->head == NULL){
        return -1;
    }
    //Remove task from head, update head pointer and size
    Task *temp = q->head;
    long long iters = temp->iterations;
    q->head = q->head->next;
    if (q->head == NULL){
        q->tail = NULL;
    }
    //free the removed task
    free(temp);
    q->size--; //Decreasing size of the queue
    //Return iterations of the removed task
    return iters;
}

//Function to check if the queue is empty
int isEmpty(TaskQueue *q) {
    return q->size == 0;
}

//Function to cleanup the queue
void cleanupQueue(TaskQueue *q) {
    while (!isEmpty(q)) dequeue(q);
}

//Pi Computation Function from the textbook
double computePi(long long n) {
    double factor = 1.0;
    double sum = 0.0;
    for (long long i = 0; i < n; i++, factor = -factor)
        sum += factor / (2 * i + 1);
    return 4.0 * sum;
}

//Worker Thread Function
void *workerThread(void *arg) {
    //Get thread ID from argument
    int threadID = *(int *)arg;
    free(arg);
    //Main loop for worker thread
    while (1) {
        //Lock the queue for safe access and no race conditions
        pthread_mutex_lock(&queueMutex);

        //Wait for work, as soon as there is work, a worker thread is signaled to wake up. pthread_cond_signal makes sure only one thread wakes up as well.
        while (isEmpty(&queue) && !shutdownFlag) {
            pthread_cond_wait(&taskCond, &queueMutex);
        }

        //Shutdown check
        //Release the lock and exit if shutdown flag is set and queue is empty
        if (shutdownFlag && isEmpty(&queue)) {
            pthread_mutex_unlock(&queueMutex);
            break;
        }

        //Get next task from the queue
        long long iterations = dequeue(&queue);
        activeTasks++;
        //Unlock the queue after getting the task, so other threads can access it and do their work.
        pthread_mutex_unlock(&queueMutex);

        // Compute π
        double pi = computePi(iterations);
        //Print result if print flag is set
        if (printOutput) {
            //Needed this lock as I was getting drd errors.
            pthread_mutex_lock(&printMutex);
            printf("Thread %d completed computed Pi using %lld iterations, the result is %.15f\n",
                   threadID, iterations, pi);
            pthread_mutex_unlock(&printMutex);
        }

        pthread_mutex_lock(&queueMutex);
        activeTasks--;
        pthread_mutex_unlock(&queueMutex);
    }

    return NULL;
}

