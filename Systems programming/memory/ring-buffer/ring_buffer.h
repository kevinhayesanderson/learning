#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define NUM_ITEMS (1 << 12)
typedef int item;

struct RingBuffer {
  item buffer[NUM_ITEMS];
  int capacity;
  int size; // number of current items (<= capacity)
  int wp;   // locations at which to write
  int rp;   // ... and read
  pthread_mutex_t lock;
  pthread_cond_t writeable;
  pthread_cond_t readable;
};


// void rb_free(struct RingBuffer *rb) {
//   pthread_cond_destroy(&rb->writeable);
//   pthread_cond_destroy(&rb->readable);
//   pthread_mutex_destroy(&rb->lock);
//   free(rb->buffer);
//   free(rb);
// }

void rb_add(struct RingBuffer *rb, item item) {
  pthread_mutex_lock(&rb->lock);
  while (rb->size == rb->capacity)
    pthread_cond_wait(&rb->writeable, &rb->lock);//atomically unlocks the mutex and waits for the condition variable to be signaled. When it is signaled, it re-acquires the mutex before returning.

  rb->buffer[rb->wp] = item;
  rb->wp = (rb->wp + 1) % rb->capacity;
  rb->size++;
  pthread_cond_signal(&rb->readable);//signal to a waiting consumer that there is now an item in the buffer
  pthread_mutex_unlock(&rb->lock);
}

item rb_get(struct RingBuffer *rb) {
  pthread_mutex_lock(&rb->lock);
  while (rb->size == 0)
    pthread_cond_wait(&rb->readable, &rb->lock);//atomically unlocks the mutex and waits for the condition variable to be signaled. When it is signaled, it re-acquires the mutex before returning.
  item item = rb->buffer[rb->rp];
  rb->rp = (rb->rp + 1) % rb->capacity;
  rb->size--;
  pthread_cond_signal(&rb->writeable);//signal to a waiting producer that there is now space in the buffer
  pthread_mutex_unlock(&rb->lock);
  return item;
}