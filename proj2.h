// proj2.h
// The second IOS project
// Author: Jakub Šediba, FIT
// Date: 27. 4. 2021
// Header file with declarations of structures and definitions for semaphore names

#ifndef PROJ2_H
#define PROJ2_H
#include <stdlib.h>
#include <stdbool.h>
#include <semaphore.h>

// Definition of semaphore names.
#define SANTA_WAKE_SEM_FNAME "/__santa_wake_sem"
#define SANTA_SLEEP_SEM_FNAME "/__santa_sleep_sem"
#define QUEUE_SEM_FNAME "/__queue_sem"
#define MEM_SEM_FNAME "/__mem_sem"
#define HITCH_SEM_FNAME "/__hitch_sem"
#define CHRISTMAS_SEM_FNAME "/__christmas_sem"


// Declaration of structure that stores the parameters.
struct Params
{
    unsigned NE;
    unsigned NR;
    unsigned TE;
    unsigned TR;
};

// Declaration of strucutre for shared memory.
struct Shared_mem
{
    unsigned operation_number;
    unsigned elves_in_queue;
    unsigned elves_in_workshop;
    unsigned reindeers_home;
    unsigned reindeers_hitched;
    bool workshop_open;
    unsigned random_seed;
};

// Declaration of structure that holds the pointers to semaphores. 
struct Sems
{
    sem_t *santa_wake;  // Used for waking up Santa.
    sem_t *santa_sleep; // Used to tell Santa he can go to sleep.
    sem_t *queue;       // Used to tell elves in the queue to do something.
    sem_t *hitch;       // Used for reindeers to wait for hitching.
    sem_t *mem;         // Used to restrict access to the shared memory, to maintain data ingerity.
    sem_t *christmas;   // Used to make Santa wait to hitch all reindeers before starting Christmas.
};

#endif