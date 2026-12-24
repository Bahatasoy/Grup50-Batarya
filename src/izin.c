// Semaforda bekleme ve iniş izni (kilit) alıp bırakma

#include "izin.h"
#include "kayit.h"
#include "common/utils.h"
#include <stdlib.h>
#include <signal.h>

#define ARA_MS 2    // iki kilit arasında bekleme

pthread_mutex_t pano = PTHREAD_MUTEX_INITIALIZER;

// Bu fonksiyon boş, sinyalin gelmesi sem_wait'i uyandırmaya yetiyor
static void uyan(int sinyal)
{
    (void)sinyal;
}

void uyandirmayi_kur(void)
{
    struct sigaction s = {0};

    s.sa_handler = uyan;
    sigaction(SIGUSR1, &s, NULL);   // SA_RESTART yok, olursa sem_wait uyanmıyor
}

void uyandir(Gorevli *g)
{
    pthread_kill(g->is, SIGUSR1);
}

// Semaforu alana kadar bekler. Alırsa 1 döner.
// Süre biterse ya da hakem "bırak" derse almadan 0 döner.
int sirada_bekle(Gorevli *g, sem_t *s, int neden, Pist *p)
{
    // boştaysa hiç beklemeden al
    if (sem_trywait(s) == 0)
        return 1;

    double basla = simdi_ms();

    // ne beklediğini panoya yaz, hakem buradan bakıyor
    pthread_mutex_lock(&pano);
    g->neden = neden;
    g->bekledigi = p;
    g->bekleme_basi = basla;
    g->uyarildi = 0;
    if (neden == IZIN) {
        p->sirada++;
        if (p->sirada > p->en_uzun_sira)
            p->en_uzun_sira = p->sirada;
    }
    pthread_mutex_unlock(&pano);

    // İlk halinde sem_timedwait ile 20 ms'de bir uyanıyordu ama iş dronelara
    // eşit dağılmadı (biri 18, biri 152 batarya). sem_wait ile düzeldi.
    int aldi = 0;
    while (!aldi && !sure_bitti && !g->birak) {
        if (sem_wait(s) == 0)
            aldi = 1;
    }

    pthread_mutex_lock(&pano);
    g->neden = BEKLEMIYOR;
    g->bekledigi = NULL;
    if (neden == IZIN) {
        p->sirada--;
        if (aldi)
            p->beklemeli++;
    }
    pthread_mutex_unlock(&pano);

    g->bekleme[neden] += simdi_ms() - basla;
    return aldi;
}

static int izin_al(Gorevli *g, Pist *p)
{
    if (izinsiz)
        return 1;
    if (!sirada_bekle(g, &p->izin, IZIN, p))
        return 0;

    pthread_mutex_lock(&pano);
    p->sahip = g->sira;
    p->alinma++;
    pthread_mutex_unlock(&pano);

    kayda_yaz(g->ad, "R%d kilidini aldı", p->kilit_no);
    return 1;
}

static void izin_birak(Gorevli *g, Pist *p)
{
    if (izinsiz)
        return;
    kayda_yaz(g->ad, "R%d kilidini bıraktı", p->kilit_no);

    // sahip, sem_post'tan önce silinmeli. Sonra silinirse
    // kilidi yeni alan kişinin adını silmiş oluruz.
    pthread_mutex_lock(&pano);
    p->sahip = -1;
    pthread_mutex_unlock(&pano);
    sem_post(&p->izin);
}

// Normalde tek kilit alınıyor. Ayar dosyasında P1=A,B satırı varsa
// önce A'nın sonra B'nin kilidi alınıyor. 3. deneyde bu kullanıldı.
int izinleri_al(Gorevli *g, Pist *p)
{
    if (g->cift[0] == NULL)
        return izin_al(g, p);

    while (izin_al(g, g->cift[0])) {
        uyu_ms(ARA_MS);     // Lab 10'daki gibi, kilitlenme oluşsun diye
        if (izin_al(g, g->cift[1]))
            return 1;

        // ikinciyi alamadı, birinciyi de geri ver
        izin_birak(g, g->cift[0]);
        if (sure_bitti)
            return 0;
        g->birak = 0;
        // hemen tekrar denerse yine kilitlenebilir, 1-10 ms arası bekle
        uyu_ms(1 + rand_r(&g->tohum) % 10);
    }
    return 0;
}

void izinleri_birak(Gorevli *g, Pist *p)
{
    if (g->cift[0] == NULL) {
        izin_birak(g, p);
    } else {
        izin_birak(g, g->cift[1]);
        izin_birak(g, g->cift[0]);
    }
}
