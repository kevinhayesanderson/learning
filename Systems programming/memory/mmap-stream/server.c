#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#define SIZE (1 << 20) // Test with this many bytes of data

int main() {
  int checksum, max, n, fd, *nums;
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
  if (ftruncate(fd, SIZE) == -1) {
    perror("ftruncate");
    exit(EXIT_FAILURE);
  }

  // mmap the shared memory object
  if ((p = mmap(NULL, SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0)) ==
      MAP_FAILED) {
    perror("mmap");
    exit(-1);
  }

  // write a bunch of random numbers to the shared memory
  nums = (int *)p; // treat the shared memory as an array of ints
  checksum = 0;
  for (int i = 0; i < max; i++) {
    n = rand();
    checksum ^= n;
    nums[i] = n;
  }
  printf("Wrote %d random ints to shared memory, checksum %d\n", max, checksum);
  for(;;);
}
