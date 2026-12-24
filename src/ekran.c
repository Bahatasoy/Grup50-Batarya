// "canli" seçeneğiyle açılan ekran. Pistlerde kaç batarya var, kim ne
// yapıyor diye 200 ms'de bir baştan çiziyor.

#include "ekran.h"
#include "batarya.h"
#include "hakem.h"
#include "common/utils.h"
#include <stdio.h>

#define YENILEME_MS 200
#define EN_COK_GOZ  30  // daha büyük pist satıra sığmıyor

#define KIRMIZI "\033[31m"
#define YESIL   "\033[32m"
#define SARI    "\033[33m"
#define NORMAL  "\033[0m"
#define SATIR_SONU "\033[K\n"   // satırda eskiden kalan yazıyı da siler

static int neden[EN_COK_GOREVLI];
static Pist *bekledigi[EN_COK_GOREVLI];
static int sahip[EN_COK_PIST];

// Ekrana yazarken pano kilidini tutmayalım diye önce kopyalıyoruz
static void panoyu_kopyala(void)
{
    pthread_mutex_lock(&pano);
    for (int i = 0; i < gorevli_sayi; i++) {
        neden[i] = gorevliler[i].neden;
        bekledigi[i] = gorevliler[i].bekledigi;
    }
    for (int i = 0; i < pist_sayi; i++)
        sahip[i] = pistler[i].sahip;
    pthread_mutex_unlock(&pano);
}

// A  # # # . .   3/5   R1 iniş izni: P2
static void pisti_ciz(int i)
{
    Pist *p = &pistler[i];
    int adet = p->adet;

    printf("  %s  ", p->ad);
    if (p->boy <= EN_COK_GOZ) {
        printf(SARI);
        for (int k = 0; k < adet; k++)
            printf("# ");
        printf(NORMAL);
        for (int k = adet; k < p->boy; k++)
            printf(". ");
    }
    printf("  %d/%d", adet, p->boy);

    printf("   R%d iniş izni: ", p->kilit_no);
    if (sahip[i] == -1)
        printf("boşta");
    else
        printf("%s", gorevliler[sahip[i]].ad);
    printf(SATIR_SONU);
}

static void gorevliyi_yaz(int i)
{
    Gorevli *g = &gorevliler[i];

    printf("  %-4s%5ld batarya  ", g->ad, g->yaptigi);
    if (neden[i] == BEKLEMIYOR)
        printf(YESIL "çalışıyor");
    else if (neden[i] == IZIN)
        printf(KIRMIZI "R%d bekliyor", bekledigi[i]->kilit_no);
    else if (neden[i] == YER)
        printf(SARI "%s dolu, bekliyor", bekledigi[i]->ad);
    else
        printf(SARI "%s boş, bekliyor", bekledigi[i]->ad);
    printf(NORMAL);
}

// Teknisyenler solda, dronelar sağda
static void gorevlileri_ciz(void)
{
    int p = 0, c = 0;   // sıradaki teknisyen ve drone

    printf("  Teknisyenler\033[K\033[40G  Dronelar" SATIR_SONU);
    while (1) {
        while (p < gorevli_sayi && gorevliler[p].kaynak != NULL)
            p++;
        while (c < gorevli_sayi && gorevliler[c].kaynak == NULL)
            c++;
        if (p >= gorevli_sayi && c >= gorevli_sayi)
            break;

        if (p < gorevli_sayi)
            gorevliyi_yaz(p++);
        printf("\033[K\033[40G");   // eski yazıyı sil, 40. sütuna git
        if (c < gorevli_sayi)
            gorevliyi_yaz(c++);
        printf(SATIR_SONU);
    }
}

static void ciz(int gecen, int toplam)
{
    char yazi[DONGU_YAZISI];
    int kac = son_durum(yazi);

    panoyu_kopyala();
    printf("\033[H");       // sol üst köşeye dön
    printf("Batarya, %d/%d saniye" SATIR_SONU SATIR_SONU, gecen, toplam);
    for (int i = 0; i < pist_sayi; i++)
        pisti_ciz(i);
    printf(SATIR_SONU);
    gorevlileri_ciz();
    printf(SATIR_SONU);
    if (kac == 0)
        printf("Kilitlenme yok" SATIR_SONU);
    else
        printf("Kilitlenme: %d, sonuncusu " KIRMIZI "%s" NORMAL SATIR_SONU, kac, yazi);
    fflush(stdout);
}

// Süre bitene kadar ekranı yeniler
void canli_izle(int saniye)
{
    double basla = simdi_ms();
    double gecen = 0;

    printf("\033[2J");      // ekranı temizle
    while (gecen < saniye * 1000.0) {
        ciz(gecen / 1000, saniye);
        uyu_ms(YENILEME_MS);
        gecen = simdi_ms() - basla;
    }
    ciz(saniye, saniye);
}
