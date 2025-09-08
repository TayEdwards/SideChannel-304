#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include <emmintrin.h> // for _mm_clflush
#include <x86intrin.h> // for __rdtscp

#define CACHE_LINE_SIZE 64             // size of cache line in bytes
#define CACHE_SIZE (64 * 1024 * 1024)  // 64mb cache size
#define FlUSH_SIZE (128 * 1024 * 1024) // 128mb just double our cache size for flush

uint64_t cycleTime();
uint64_t cycleTimeCold();


int main()
{
    cycleTimeCold(); // measure access time in CPU cycles
    printf("\n");
    cycleTime(); // measure access time in CPU cycles with cold cache
    return 0;
}

uint64_t cycleTime()
{
    int junk = 0;
    uint64_t time1, time2;
    uint8_t *array = malloc(CACHE_SIZE); // 64mb our large memory size

    //double our loop each time 8k 16k 32k ... 64mb
    for (size_t kb = 1 * 4096; kb <= CACHE_SIZE; kb *= 2)
    {
        uint64_t total_time = 0; // reset total time for each kb size

        //do 10 runs for each of our kb sizes
        for (int run = 0; run < 10; run++)
        {
            // flush the cache we need to clear it out
            for (size_t i = 0; i < kb; i += CACHE_LINE_SIZE)
            {
                _mm_clflush(&array[i]);
            }
            // warm the cache
            for (size_t i = 0; i < kb; i += CACHE_LINE_SIZE)
            {
                array[i]++;
            }
            // start the timer
            time1 = __rdtscp(&junk);
            for (size_t i = 0; i < kb; i += CACHE_LINE_SIZE)
            {
                junk += array[i];

            }
            time2 = __rdtscp(&junk); // end the timer
            // calculate the time taken for this run
            total_time += (time2 - time1);
        }
        // 10 runs average
        size_t num1 = kb / CACHE_LINE_SIZE; // number of cache lines accessed
        uint64_t average = total_time / (10 * num1); // average time per cache line access
        printf(" Warmed acces time %zukb and average %lu CPU cycles\n", kb/1024, average);

    }
    free(array); // free the allocated memory
    return 0;
}

uint64_t cycleTimeCold()
{
    int junk = 0;
    uint64_t time3, time4;
    uint8_t *array = malloc(CACHE_SIZE); // 64mb our large memory size

    for (size_t kb = 1 * 4096; kb <= CACHE_SIZE; kb *= 2)
    {
        uint64_t total_time = 0; // reset total time for each kb size
        for (int run = 0; run < 10; run++)
        {
            // flush the cache we need to clear it out
            for (size_t i = 0; i < kb; i += CACHE_LINE_SIZE)
            {
                _mm_clflush(&array[i]);
            }
            // start the timer
            time3 = __rdtscp(&junk);
            for (size_t i = 0; i < kb; i += CACHE_LINE_SIZE)
            {
                junk += array[i];
            }
            time4 = __rdtscp(&junk);
            total_time += (time4 - time3);
        }
        // 10 runs average
        size_t num1 = kb / CACHE_LINE_SIZE; // number of cache lines accessed
        uint64_t average = total_time / (10 * num1); // average time per cache line access
        printf("Cold acces time %zukb and average %lu CPU cycles\n", kb/1024, average);

    }
    free(array); // free the allocated memory
    return 0;
}



