#ifndef HAKEM_H
#define HAKEM_H

#include "batarya.h"

#define DONGU_YAZISI (EN_COK_GOREVLI * 80)

void *hakem(void *arg);
int  son_durum(char *yazi);     // kaçıncı kilitlenme olduğunu döndürür
void kilitlenme_ozeti(double dakika);

#endif
