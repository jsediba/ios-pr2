// proj2.c
// The second IOS project
// Author: Jakub Šediba, FIT
// Date: 27. 4. 2021
// The program for the second project
// Version: 4.0 - Modified the random wait time from rand() to rand_r()

#include "proj2.h"
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <semaphore.h>
#include <stdarg.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h>
#include <signal.h>
#include <time.h>

/**
 * @brief A function that outputs formated string to a target file.
 * 
 * @param f pointer to the target file.
 * @param fmt format string.
 * @param ... arguments for the format string.
 */
void output_msg(FILE *f, const char *fmt, ...)
{
    va_list variables;
    va_start(variables, fmt);
    vfprintf(f, fmt, variables);
    fflush(f);
    va_end(variables);
}

/**
 * @brief A function that prints out the correct syntax for running the program.
 * 
 */
void print_syntax()
{
    fprintf(stderr, "Incorrect parameters. Run with following parameters:\n./proj2 NE NR TE TR\n\
    NE - Number of Elves, 0<NE<1000\n\
    NR - Number of Reindeers, 0<NR<20\n\
    TE - Maximum work time of Elf in miliseconds, 0<=TE<=1000\n\
    RE - Maximum holiday time of Reindeer in miliseconds, 0<=RE<=1000\n\
    NR, NR, TE, RE must be non negative integers.\n");
}

/**
 * @brief A function that checks the parameters with which the program was run and stores them in a structure.
 * 
 * @param argv pointer to arguments of the main program.
 * @param parameters pointer to a structure which will be filled with the parameters. 
 * @return 0 on success. 1 if the program was run with incorrect arguments.
 */
int get_params(char **argv, struct Params *parameters)
{
    // Checks the format of all 4 arguments necessary and if they are correct, stores them in the parameters structure.
    char *check = NULL;
    parameters->NE = (unsigned)strtol(argv[1], &check, 10);
    if (*check != 0 || (parameters->NE <= 0 || parameters->NE >= 1000))
    {
        return 1;
    }
    parameters->NR = (unsigned)strtol(argv[2], &check, 10);
    if (*check != 0 || (parameters->NR <= 0 || parameters->NR >= 20))
    {
        return 1;
    }
    parameters->TE = (unsigned)strtol(argv[3], &check, 10);
    if (*check != 0 || parameters->TE > 1000)
    {
        return 1;
    }
    parameters->TR = (unsigned)strtol(argv[4], &check, 10);
    if (*check != 0 || parameters->TR > 1000)
    {
        return 1;
    }
    return 0;
}

/**
 * @brief A function that closes and unlinks the semaphores, unmaps the shared memory and closes the output_file
 * 
 * @param level the level of cleanup which needs to be done.
 * @param output_file pointer to the output file.
 * @param shared_memory pointer to the shared memory.
 * @param semaphores pointer to the structure which holds the semaphore pointers.
 * @param pid_array pointer to the allocated array of process IDs.
 */
void cleanup(int level, FILE *output_file, struct Shared_mem *shared_memory, struct Sems *semaphores, pid_t *pid_array)
{
    //Switch with fallthrough attribute used in the cleanup.
    switch (level)
    {
    case 7:
        // Frees the array of process IDs.
        if (pid_array != NULL)
        {
            free(pid_array);
        }
        __attribute__((fallthrough));
    case 6:
        //Closes and unlinks the christmas semaphore.
        sem_close(semaphores->christmas);
        sem_unlink(CHRISTMAS_SEM_FNAME);
        __attribute__((fallthrough));
    case 5:
        //Closes and unlinks the memory semaphore.
        sem_close(semaphores->mem);
        sem_unlink(MEM_SEM_FNAME);
        __attribute__((fallthrough));
    case 4:
        //Closes and unlinks the hitch semaphore.
        sem_close(semaphores->hitch);
        sem_unlink(HITCH_SEM_FNAME);
        __attribute__((fallthrough));
    case 3:
        //Closes and unlinks the queue semaphore.
        sem_close(semaphores->queue);
        sem_unlink(QUEUE_SEM_FNAME);
        __attribute__((fallthrough));
    case 2:
        //Closes and unlinks the santa_sleep semaphore.
        sem_close(semaphores->santa_sleep);
        sem_unlink(SANTA_SLEEP_SEM_FNAME);
        __attribute__((fallthrough));
    case 1:
        //Closes and unlinks the santa_wake semaphore.
        sem_close(semaphores->santa_wake);
        sem_unlink(SANTA_WAKE_SEM_FNAME);
        __attribute__((fallthrough));
    case 0:
        // Unmaps the shared memory.
        munmap(shared_memory, sizeof(struct Shared_mem));
        // Closes the output file.
        fclose(output_file);
    }
}

/**
 * @brief A function that opens the semaphores. Calls the cleanup function on error.
 * 
 * @param output_file a pointer to the output file.
 * @param shared_memory a pointer to the shared memory.
 * @param semaphores a pointer to the structure which holds the semaphore pointers.
 * @return 0 on success. 1 on error.
 */
int setup_semaphores(FILE *output_file, struct Shared_mem *shared_memory, struct Sems *semaphores)
{
    // Opens the santa_wake semaphore.
    semaphores->santa_wake = sem_open(SANTA_WAKE_SEM_FNAME, O_CREAT, 0660, 0);
    if (semaphores->santa_wake == SEM_FAILED)
    {
        // On error calls the cleanup function with appropriate level and prints the error message.
        cleanup(0, output_file, shared_memory, semaphores, NULL);
        fprintf(stderr, "Error while creating the santa_wake semaphore.\n");
        return 1;
    }

    // Opens the santa_sleep semaphore.
    semaphores->santa_sleep = sem_open(SANTA_SLEEP_SEM_FNAME, O_CREAT, 0660, 0);
    if (semaphores->santa_sleep == SEM_FAILED)
    {
        // On error calls the cleanup function with appropriate level and prints the error message.
        cleanup(1, output_file, shared_memory, semaphores, NULL);
        fprintf(stderr, "Error while creating the santa_sleep semaphore.\n");
        return 1;
    }

    // Opens the queue semaphore.
    semaphores->queue = sem_open(QUEUE_SEM_FNAME, O_CREAT, 0660, 0);
    if (semaphores->queue == SEM_FAILED)
    {
        // On error calls the cleanup function with appropriate level and prints the error message.
        cleanup(2, output_file, shared_memory, semaphores, NULL);
        fprintf(stderr, "Error while creating the queuesemaphore.\n");
        return 1;
    }

    // Opens the hitch semaphore.
    semaphores->hitch = sem_open(HITCH_SEM_FNAME, O_CREAT, 0660, 0);
    if (semaphores->hitch == SEM_FAILED)
    {
        // On error calls the cleanup function with appropriate level and prints the error message.
        cleanup(3, output_file, shared_memory, semaphores, NULL);
        fprintf(stderr, "Error while creating the hitch semaphore.\n");
        return 1;
    }

    // Opens the memory semaphore.
    semaphores->mem = sem_open(MEM_SEM_FNAME, O_CREAT, 0660, 1);
    if (semaphores->mem == SEM_FAILED)
    {
        // On error calls the cleanup function with appropriate level and prints the error message.
        cleanup(4, output_file, shared_memory, semaphores, NULL);
        fprintf(stderr, "Error while creating the mem semaphore.\n");
        return 1;
    }

    // Opens the christmas semaphore.
    semaphores->christmas = sem_open(CHRISTMAS_SEM_FNAME, O_CREAT, 0660, 0);
    if (semaphores->christmas == SEM_FAILED)
    {
        // On error calls the cleanup function with appropriate level and prints the error message.
        cleanup(5, output_file, shared_memory, semaphores, NULL);
        fprintf(stderr, "Error while creating the christmas semaphore.\n");
        return 1;
    }
    return 0;
}

/**
 * @brief A function for the Santa process.
 * 
 * @param output_file pointer to the output file.
 * @param parameters pointer to the structure with parameters.
 * @param shared_memory pointer to the shared memory.
 * @param semaphores pointer to the strucutre which holds semaphore pointers.
 */
void santa_function(FILE *output_file, struct Params *parameters, struct Shared_mem *shared_memory, struct Sems *semaphores, pid_t *pid_array)
{
    // Waits for the memory semaphore for data integrity and prints the start message.
    sem_wait(semaphores->mem);
    output_msg(output_file, "%d: Santa: going to sleep\n", shared_memory->operation_number++);
    sem_post(semaphores->mem);

    // Infinite loop for helping elves and waiting for reindeers. 
    while (1)
    {
        // Waits to be woken up by an elf or reindeer.
        sem_wait(semaphores->santa_wake);
        sem_wait(semaphores->mem);
        if (shared_memory->reindeers_home == parameters->NR && shared_memory->workshop_open == true)
        {
            // If he was woken up and all reindeers are home, he was woken up by a reindeer and closes the workshop.
            output_msg(output_file, "%d: Santa: closing workshop\n", shared_memory->operation_number++);
            shared_memory->workshop_open = false;
            // Tells all elves in the queue they can continue.
            for (unsigned i = 0; i < shared_memory->elves_in_queue; i++)
            {
                sem_post(semaphores->queue);
            }
            // Tells all reindeers they can get hitched.
            for (unsigned i = 0; i < shared_memory->reindeers_home; i++)
            {
                sem_post(semaphores->hitch);
            }
            sem_post(semaphores->mem);

            // Waits for all reindeers to get hitched, starts Christmas, cleans up and exits.
            sem_wait(semaphores->christmas);
            sem_wait(semaphores->mem);
            output_msg(output_file, "%d: Santa: Christmas started\n", shared_memory->operation_number++);
            sem_post(semaphores->mem);
            cleanup(7, output_file, shared_memory, semaphores, pid_array);
            exit(0);
        }
        else
        {
            // If he was woken up and reindeers aren't all home, he was woken up by an elf and he starts helping
            output_msg(output_file, "%d: Santa: helping elves\n", shared_memory->operation_number++);
            // Lets 3 elves from queue into the workshop
            for (int i = 0; i < 3; i++)
            {
                shared_memory->elves_in_queue--;
                sem_post(semaphores->queue);
                shared_memory->elves_in_workshop++;
            }
            sem_post(semaphores->mem);

            // Waits for all elves to get help, and goes to sleep.
            sem_wait(semaphores->santa_sleep);
            sem_wait(semaphores->mem);
            output_msg(output_file, "%d: Santa: going to sleep\n", shared_memory->operation_number++);
            sem_post(semaphores->mem);
        }
    }
}

/**
 * @brief A function for the Elf processes.
 * 
 * @param elfID ID of the elf.
 * @param output_file pointer to the output file.
 * @param parameters pointer to the structure with parameters.
 * @param shared_memory pointer to the shared memory.
 * @param semaphores pointer to the strucutre which holds semaphore pointers.
 */
void elf_function(int elfID, FILE *output_file, struct Params *parameters, struct Shared_mem *shared_memory, struct Sems *semaphores, pid_t *pid_array)
{
    // Waits for the memory semaphore for data integrity and prints the start message.
    sem_wait(semaphores->mem);
    output_msg(output_file, "%d: Elf %d: started\n", shared_memory->operation_number++, elfID);
    sem_post(semaphores->mem);

    while (1)
    {
        // Sleeps for random duration from the interval <0, TE> ms to simulate elf working.
        if (parameters->TE != 0)
        {
            usleep(rand_r(&shared_memory->random_seed) % (parameters->TE * 1000));
        }

        // Waits for memory semaphore and prints that the elf needs help
        sem_wait(semaphores->mem);
        output_msg(output_file, "%d: Elf %d: need help\n", shared_memory->operation_number++, elfID);
        if (shared_memory->workshop_open == false)
        {
            // If an elf needs help, but the workshop is already closed, he takes holidays, cleans up and exits.
            output_msg(output_file, "%d: Elf %d: taking holidays\n", shared_memory->operation_number++, elfID);
            sem_post(semaphores->mem);
            cleanup(7, output_file, shared_memory, semaphores, pid_array);
            exit(0);
        }

        // Elf stands queues up in front of the workshop.
        shared_memory->elves_in_queue++;
        if (shared_memory->elves_in_queue == 3)
        {
            // If he is the third elf in front of the workshop, he wakes up Santa.
            sem_post(semaphores->santa_wake);
        }
        sem_post(semaphores->mem);

        // Waits for Santa to tell him he should do something.
        sem_wait(semaphores->queue);
        sem_wait(semaphores->mem);
        if (shared_memory->workshop_open == false)
        {
            // If the workshop is closed, Santa started hitching reindeers and told all elves to take holidays.
            // He takes holidays, cleans up and exits.
            output_msg(output_file, "%d: Elf %d: taking holidays\n", shared_memory->operation_number++, elfID);
            sem_post(semaphores->mem);
            cleanup(7, output_file, shared_memory, semaphores, pid_array);
            exit(0);
        }

        // Elf gets help, and decrements the elves_in_workshop counter. 
        output_msg(output_file, "%d: Elf %d: get help\n", shared_memory->operation_number++, elfID);
        shared_memory->elves_in_workshop--;
        if (shared_memory->elves_in_workshop == 0)
        {
            //If this was the last elf in the workshop, tells Santa he can go to sleep.
            sem_post(semaphores->santa_sleep);
        }
        sem_post(semaphores->mem);
    }
}

/**
 * @brief A function for the Reindeer processes.
 * 
 * @param reindeerID ID of the reindeer.
 * @param output_file pointer to the output file.
 * @param parameters pointer to the structure with parameters.
 * @param shared_memory pointer to the shared memory.
 * @param semaphores pointer to the strucutre which holds semaphore pointers.
 */
void reindeer_function(int reindeerID, FILE *output_file, struct Params *parameters, struct Shared_mem *shared_memory, struct Sems *semaphores, pid_t *pid_array)
{
    // Waits for the memory semaphore for data integrity and prints the start message.
    sem_wait(semaphores->mem);
    output_msg(output_file, "%d: RD %d: rstarted\n", shared_memory->operation_number++, reindeerID);
    sem_post(semaphores->mem);

    // Waits for Reindeer to come home
    if (parameters->TR != 0)
    {
        // Sleeps for random duration from the interval <TR/2, TR> ms to simulate reindeer on holidays.
        usleep(((parameters->TR * 1000) / 2) + (rand_r(&shared_memory->random_seed) % ((parameters->TR / 2) * 1000)));
    }

    // Waits for the memory semaphore 
    sem_wait(semaphores->mem);
    // Prints the return home message and increments the counter for reindeers that are home.
    output_msg(output_file, "%d: RD %d: return home\n", shared_memory->operation_number++, reindeerID);
    shared_memory->reindeers_home++;
    if (shared_memory->reindeers_home == parameters->NR)
    {
        // If this was the last reindeer to come home, wakes up Santa.
        sem_post(semaphores->santa_wake);
    }
    sem_post(semaphores->mem);

    // Waits to get hitched by santa.
    sem_wait(semaphores->hitch);
    sem_wait(semaphores->mem);
    // Prints the get hitched message and incremets the hitched reindeer counter.
    output_msg(output_file, "%d: RD %d: get hitched\n", shared_memory->operation_number++, reindeerID);
    shared_memory->reindeers_hitched++;
    if (shared_memory->reindeers_hitched == parameters->NR)
    {
        // If this was the last reindeer that got hitched, lets the Santa know he Christmas can start. 
        sem_post(semaphores->christmas);
    }
    sem_post(semaphores->mem);

    // Reindeer is done, cleans up and exits.
    cleanup(7, output_file, shared_memory, semaphores, pid_array);
    exit(0);
}

/**
 * @brief A function which kills child processes.
 * 
 * @param pid_array pointer to the array of process IDs.
 * @param pid_pos the number of processes that need to be killed.
 */
void kill_children(pid_t *pid_array, int pid_pos)
{
    for (int i = 0; i < pid_pos; i++)
    {
        // Send the SIGKILL signal to a process in the pid_array.
        kill(pid_array[i], SIGKILL);
    }
}

int main(int argc, char **argv)
{
    // Checks the argument count.
    if (argc != 5)
    {
        print_syntax();
        exit(1);
    }

    // Declares the parameters structure and fills them using the get_params function. 
    struct Params parameters;
    if (get_params(argv, &parameters) != 0)
    {
        // If the program was ran with incorrect arguments, prints the correct syntax and exits.
        print_syntax();
        exit(1);
    }


    // Opens the output file, on error prints the error message and exits.
    FILE *output_file = fopen("proj2.out", "w");
    if (output_file == NULL)
    {
        fprintf(stderr, "Error while opening output file.\n");
        exit(1);
    }

    // Initializes the shared memory, on error close the output file, prints an error message and exits.
    struct Shared_mem *shared_memory = mmap(NULL, sizeof(struct Shared_mem), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (shared_memory == MAP_FAILED)
    {
        fclose(output_file);
        fprintf(stderr, "Error while creating shared memory.\n");
        exit(1);
    }

    // Sets up the the shared memory to proper starting values.
    shared_memory->operation_number = 1;
    shared_memory->elves_in_queue = 0;
    shared_memory->elves_in_workshop = 0;
    shared_memory->reindeers_home = 0;
    shared_memory->reindeers_hitched = 0;
    shared_memory->workshop_open = true;
    shared_memory->random_seed = time(NULL);

    // Unlinks the semaphores with defined names. This is only here in case someone left semaphores with the same names in memory.
    sem_unlink(SANTA_WAKE_SEM_FNAME);
    sem_unlink(SANTA_SLEEP_SEM_FNAME);
    sem_unlink(QUEUE_SEM_FNAME);
    sem_unlink(HITCH_SEM_FNAME);
    sem_unlink(MEM_SEM_FNAME);
    sem_unlink(CHRISTMAS_SEM_FNAME);


    // Declares the semaphores structure and sets it up. On error exits.
    struct Sems semaphores;
    if (setup_semaphores(output_file, shared_memory, &semaphores) != 0)
    {
        exit(1);
    }

    // Allocates memory for the array of child process IDs.
    pid_t *pid_array = calloc(1, (parameters.NE + parameters.NR + 1) * sizeof(pid_t));
    if (pid_array == NULL)
    {
        // On error cleans up, prints an error message and exits.
        cleanup(6, output_file, shared_memory, &semaphores, NULL);
        fprintf(stderr, "Error while allocating memory for PIDs.\n");
        exit(1);
    }
    // Initializes the child process counter to 0.
    int pid_pos = 0;

    // Forks the process, creaing a child process for Santa
    pid_t process_id = fork();
    if (process_id == 0)
    {
        // The newly created process, enters the santa_function.
        santa_function(output_file, &parameters, shared_memory, &semaphores, pid_array);
    }
    else if (process_id == -1)
    {
        // On fork error, prints an error message, calls cleanup and exits.
        fprintf(stderr, "Error while creating processes.\n");
        cleanup(7, output_file, shared_memory, &semaphores, pid_array);
        exit(1);
    }
    else
    {
        // The original process store the processID of santa process in the process ID array.
        pid_array[pid_pos++] = process_id;
    }

    for (unsigned elfID = 1; elfID <= parameters.NE; elfID++)
    {
        // Forks the process, creaing a child process for an elf.
        process_id = fork();
        if (process_id == 0)
        {
            // The newly created process, enters the elf_function.
            elf_function(elfID, output_file, &parameters, shared_memory, &semaphores, pid_array);
        }
        else if (process_id == -1)
        {
            // On fork error, prints an error message, calls cleanup and exits.
            kill_children(pid_array, pid_pos);
            fprintf(stderr, "Error while creating processes.\n");
            cleanup(7, output_file, shared_memory, &semaphores, pid_array);
            exit(1);
        }
        else
        {
            // The original process store the processID of new elf process in the process ID array.
            pid_array[pid_pos++] = process_id;
        }
    }

    for (unsigned reindeerID = 1; reindeerID <= parameters.NR; reindeerID++)
    {
        // Forks the process, creaing a child process for a reindeer.
        process_id = fork();
        if (process_id == 0)
        {
            // The newly created process, enters the reindeer_function.
            reindeer_function(reindeerID, output_file, &parameters, shared_memory, &semaphores, pid_array);
        }
        else if (process_id == -1)
        {
            // On fork error, prints an error message, calls cleanup and exits.
            kill_children(pid_array, pid_pos);
            fprintf(stderr, "Error while creating processes.\n");
            cleanup(7, output_file, shared_memory, &semaphores, pid_array);
            exit(1);
        }
        else
        {
            // The original process store the processID of new elf process in the process ID array.
            pid_array[pid_pos++] = process_id;
        }
    }

    // Waits for all child processes to finish.
    while(wait(NULL)>0);

    // Cleans up and exits.
    cleanup(7, output_file, shared_memory, &semaphores, pid_array);
    exit(0);
}