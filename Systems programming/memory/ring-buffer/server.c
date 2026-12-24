#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include "ring_buffer.h"

#define SIZE (1 << 20) // Test with this many bytes of data

int main() {
  int checksum, max, n, fd;
  void *p;

  srand(0x1234);
  max = SIZE / sizeof(int);

  // open a shared memory object and mmap it
  if ((fd = shm_open("/mmap-stream", O_CREAT | O_RDWR, S_IRUSR | S_IWUSR)) <
      0) {
    perror("shm_open");
    exit(-1);
  }

  // Set the shared memory object's size before mapping or accessing it
  if (ftruncate(fd, sizeof(struct RingBuffer))) {
    perror("ftruncate");
    exit(EXIT_FAILURE);
  }

  // mmap the shared memory object
  if ((p = mmap(NULL, sizeof(struct RingBuffer), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0)) ==
      MAP_FAILED) {
    perror("mmap");
    exit(-1);
  }

  // initialize the ring buffer in shared memory
  struct RingBuffer *rb = (struct RingBuffer *)p;
  
  rb->capacity = NUM_ITEMS;
  rb->size = 0;
  rb->wp = 0;
  rb->rp = 0;

  pthread_mutexattr_t mattr;
  pthread_condattr_t cattr;
  pthread_mutexattr_init(&mattr);
  pthread_mutexattr_setpshared(&mattr, PTHREAD_PROCESS_SHARED);
  pthread_condattr_init(&cattr);
  pthread_condattr_setpshared(&cattr, PTHREAD_PROCESS_SHARED);

  pthread_mutex_init(&rb->lock, &mattr);
  pthread_cond_init(&rb->writeable, &cattr);
  pthread_cond_init(&rb->readable, &cattr);

  checksum = 0;
  for (int i = 0; i < max; i++) {
    n = rand();
    checksum ^= n;
    rb_add(rb, n);
  }
  printf("Wrote %d random ints to shared memory, checksum %d\n", max, checksum);
  for(;;);
}
