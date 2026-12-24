#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <errno.h>
#include <time.h>

double simdi_ms(void)
{
    static struct timespec ilk;     // ilk çağrıldığı an, sıfır noktamız
    struct timespec s;

    clock_gettime(CLOCK_MONOTONIC, &s);
    if (ilk.tv_sec == 0)
        ilk = s;
    return (s.tv_sec - ilk.tv_sec) * 1000.0 + (s.tv_nsec - ilk.tv_nsec) / 1000000.0;
}

// sleep() saniye alıyor, bize milisaniye lazım. nanosleep aynı işi yapıyor.
void uyu_ms(int ms)
{
    struct timespec kalan;

    kalan.tv_sec = ms / 1000;
    kalan.tv_nsec = (ms % 1000) * 1000000L;
    // sinyal gelip uykuyu bölerse kalan süre kadar tekrar uyu
    while (nanosleep(&kalan, &kalan) == -1 && errno == EINTR)
        ;
}

void hata_ver(const char *mesaj, ...)
{
    va_list v;

    va_start(v, mesaj);
    fprintf(stderr, "Hata: ");
    vfprintf(stderr, mesaj, v);
    fprintf(stderr, "\n");
    va_end(v);
    exit(1);
}
