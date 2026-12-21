#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>

#define SIZE (1 << 20) // Test with this many bytes of data

int main() {
  int checksum, max, n, fd, *nums;
  void *p;
  struct timespec start, end;

  max = SIZE / sizeof(int);

  // open a shared memory object and mmap it
  if ((fd = shm_open("/mmap-stream", O_RDWR, S_IRUSR | S_IWUSR)) <
      0) {
    perror("shm_open");
    exit(-1);
  }

  // mmap the shared memory object
  if ((p = mmap(NULL, SIZE, PROT_READ, MAP_SHARED, fd, 0)) ==
      MAP_FAILED) {
    perror("mmap");
    exit(-1);
  }

  // read a bunch of data
  nums = (int *)p;
  checksum = 0;
  clock_gettime(CLOCK_MONOTONIC, &start);
  for (int i = 0; i < max; i++) {
    n = nums[i];
    checksum ^= n;
  }
  clock_gettime(CLOCK_MONOTONIC, &end);

  float secs =
      (float)(end.tv_nsec - start.tv_nsec) / 1e9 + (end.tv_sec - start.tv_sec);
  float mibs = (float)SIZE / secs / (1 << 20);

  printf("Received at %.3f MiB/s. Checksum: %d\n", mibs, checksum);
}
