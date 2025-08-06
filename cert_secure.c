#define _GNU_SOURCE
#define ITER 100
#define TC 2

#include <semaphore.h>
#include <pthread.h>
#include <string.h>
#include <stdio.h>
#include <fcntl.h>

char random[] = "abcdefghijklmnopqrstuvwxyz";

typedef struct {
 sem_t create;
 sem_t created;
 sem_t *str_sem;
} sems;

void *producer_routine(void *arg)
{
   int  i = 0;
   sems *semaphores = (sems *)arg;
  
   while (i++ < ITER)
   {
      // waiting for creation permission
      sem_wait(&semaphores->create);
    
      // to avoid data race we need to protect the shared resource
      sem_wait(semaphores->str_sem);
      strfry(random); // scrambles a string
      sem_post(semaphores->str_sem);
    
      // indicate the string was "created"
      sem_post(&semaphores->created);
   }
   return (NULL);
}

void *consumer_routine(void *arg)
{
   int  i = 0;
   sems *semaphores = (sems *)arg;
  
   while (i++ < ITER)
   {
      // waits for something to be created.
      // will only consume the string if it has been created.
      sem_wait(&semaphores->created);
    
      sem_wait(semaphores->str_sem);
      printf("%s\n", random);
      sem_post(semaphores->str_sem);
    
      // set create to 1 to allow the producer thread
      // to make another string.
      sem_post(&semaphores->create);
   }
   return (NULL);
}

int main(void)
{
   // unlinking in case it already exists
   sem_unlink("named_semaphore");
   sems  semaphores;
   sem_t  *str_sem;
   pthread_t consumer;
   pthread_t producer;
   
   // since no string was "created" we set the create sem to 1
   // so the producer may start creating the new string
   sem_init(&semaphores.create, 0, 1);
   sem_init(&semaphores.created, 0, 0);

   // we could use a mutex in the place of this semaphore since
   // it's only here to avoid data races
   str_sem = sem_open("named_semaphore", O_RDWR | O_CREAT, 0777, 1);
   semaphores.str_sem = str_sem;
  
   // we want to pass the semaphores struct to the routine functions.
   pthread_create(&producer, NULL, producer_routine, (void *)&semaphores);
   pthread_create(&consumer, NULL, consumer_routine, (void *)&semaphores);
  
   pthread_join(producer, NULL);
   pthread_join(consumer, NULL);

   // unnamed semaphores are properly 'closed' by destroying them 
   sem_destroy(&semaphores.create);
   sem_destroy(&semaphores.created);

   // named semaphores needs to be closed and unlinked from the system
   sem_close(semaphores.str_sem);
   sem_unlink("named_semaphore");
}