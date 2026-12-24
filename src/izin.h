#ifndef IZIN_H
#define IZIN_H

#include "batarya.h"

int  sirada_bekle(Gorevli *g, sem_t *s, int neden, Pist *p);
int  izinleri_al(Gorevli *g, Pist *p);
void izinleri_birak(Gorevli *g, Pist *p);
void uyandirmayi_kur(void);
void uyandir(Gorevli *g);

#endif
