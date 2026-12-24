// Sınırlı tampon (pist)

#include "pist.h"
#include "izin.h"
#include "kayit.h"
#include "common/utils.h"
#include <stdlib.h>
#include <string.h>

atomic_long ihlal;

void pist_kur(Pist *p, const char *ad, int boy)
{
    strcpy(p->ad, ad);      // uzunluğuna plan.c'de bakıldı
    p->boy = boy;
    p->sahip = -1;
    p->goz = calloc(boy, sizeof(Batarya));
    if (p->goz == NULL)
        hata_ver("%s tamponu için bellek ayrılamadı", ad);

    sem_init(&p->bos, 0, boy);      // başta bütün gözler boş
    sem_init(&p->dolu, 0, 0);
    sem_init(&p->izin, 0, 1);
}

void pist_kaldir(Pist *p)
{
    sem_destroy(&p->bos);
    sem_destroy(&p->dolu);
    sem_destroy(&p->izin);
    free(p->goz);
}

int pist_dolu_mu(Pist *p)
{
    return p->adet == p->boy;
}

int pist_bos_mu(Pist *p)
{
    return p->adet == 0;
}

// Sona ekler. Kilit alınmadan çağrılmamalı.
int pist_ekle(Pist *p, Batarya b)
{
    if (pist_dolu_mu(p))
        return 0;
    b.kondu = simdi_ms();
    p->goz[p->son] = b;
    p->son = (p->son + 1) % p->boy;
    p->adet++;
    p->konan++;
    return 1;
}

// Baştan alır. Bu da kilitle çağrılmalı.
int pist_cikar(Pist *p, Batarya *b)
{
    if (pist_bos_mu(p))
        return 0;
    *b = p->goz[p->bas];
    p->bas = (p->bas + 1) % p->boy;
    p->adet--;
    p->alinan++;
    p->durus += simdi_ms() - b->kondu;
    return 1;
}

// Karşılıklı dışlama gerçekten çalışıyor mu diye sayıyoruz.
// İçeri giren kişi içeride birini görürse kilit işe yaramamış demektir.
static void iceri_gir(Pist *p)
{
    if (atomic_fetch_add(&p->iceride, 1) != 0)
        ihlal++;
}

static void disari_cik(Pist *p)
{
    atomic_fetch_sub(&p->iceride, 1);
}

// Önce boş yer, sonra kilit (slayttaki sıra). Ters denedik, program kilitlendi:
// kilidi alan dolu pistte yer bekliyor, drone da kilidi alıp yer açamıyor.
int batarya_koy(Gorevli *g, Pist *p, Batarya b)
{
    if (!sirada_bekle(g, &p->bos, YER, p))
        return 0;
    if (!izinleri_al(g, p)) {
        sem_post(&p->bos);      // yeri kullanmadı, geri ver
        return 0;
    }

    // kritik bölge
    iceri_gir(p);
    int oldu = pist_ekle(p, b);
    kayda_yaz(g->ad, "%ld numaralı bataryayı %s pistine koydu (%d/%d)",
                b.no, p->ad, p->adet, p->boy);
    disari_cik(p);

    izinleri_birak(g, p);
    sem_post(&p->dolu);
    return oldu;
}

int batarya_al(Gorevli *g, Pist *p, Batarya *b)
{
    if (!sirada_bekle(g, &p->dolu, BATARYA, p))
        return 0;
    if (!izinleri_al(g, p)) {
        sem_post(&p->dolu);
        return 0;
    }

    // kritik bölge
    iceri_gir(p);
    int oldu = pist_cikar(p, b);
    kayda_yaz(g->ad, "%ld numaralı bataryayı %s pistinden aldı (%d/%d)",
                b->no, p->ad, p->adet, p->boy);
    disari_cik(p);

    izinleri_birak(g, p);
    sem_post(&p->bos);
    return oldu;
}
