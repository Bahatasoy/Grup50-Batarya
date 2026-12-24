#ifndef PIST_H
#define PIST_H

#include "batarya.h"

void pist_kur(Pist *p, const char *ad, int boy);
void pist_kaldir(Pist *p);
int  pist_dolu_mu(Pist *p);
int  pist_bos_mu(Pist *p);
int  pist_ekle(Pist *p, Batarya b);
int  pist_cikar(Pist *p, Batarya *b);

// teknisyen ve drone bu ikisini çağırıyor, izin alma bunların içinde
int  batarya_koy(Gorevli *g, Pist *p, Batarya b);
int  batarya_al(Gorevli *g, Pist *p, Batarya *b);

extern atomic_long ihlal;   // piste aynı anda iki kişi dokunursa artar

#endif
