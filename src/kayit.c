// Uçuş kaydı (log) ve sondaki özet

#include "kayit.h"
#include "batarya.h"
#include "pist.h"
#include "hakem.h"
#include "common/utils.h"
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <sys/resource.h>

static FILE *kayit;
static char kayit_adi[96];
static pthread_mutex_t kayit_kilidi = PTHREAD_MUTEX_INITIALIZER;

// planlar/1_sakin.txt için kayitlar/1_sakin.log açılır
void kayit_ac(const char *plan_yolu)
{
    char ad[64];
    const char *bas = strrchr(plan_yolu, '/');

    if (bas == NULL)
        bas = plan_yolu;
    else
        bas++;
    snprintf(ad, sizeof(ad), "%s", bas);
    char *nokta = strrchr(ad, '.');
    if (nokta != NULL)
        *nokta = '\0';

    mkdir("kayitlar", 0755);        // klasör zaten varsa bir şey yapmıyor
    snprintf(kayit_adi, sizeof(kayit_adi), "kayitlar/%s.log", ad);
    kayit = fopen(kayit_adi, "w");
    if (kayit == NULL)
        hata_ver("%s dosyası açılamadı", kayit_adi);
}

// Her satır: zaman (ms), kim, ne yaptı
// Saniyede binlerce satır oluyor, o yüzden ekrana değil dosyaya yazıyoruz.
void kayda_yaz(const char *kim, const char *ne, ...)
{
    va_list v;

    va_start(v, ne);
    pthread_mutex_lock(&kayit_kilidi);
    fprintf(kayit, "%10.3f  %-5s ", simdi_ms(), kim);
    vfprintf(kayit, ne, v);
    fprintf(kayit, "\n");
    pthread_mutex_unlock(&kayit_kilidi);
    va_end(v);
}

void kayit_kapat(void)
{
    fclose(kayit);
    printf("\nUçuş kaydı: %s\n", kayit_adi);
}

static double ortalama(double toplam, double adet)
{
    if (adet == 0)
        return 0;
    return toplam / adet;
}

// Kaybolan ya da iki kere alınan batarya var mı?
// Kilitsiz denemede adetler tuttuğu halde numara toplamı tutmadı,
// o yüzden ikisine de bakıyoruz.
static void bataryalari_say(double sn)
{
    long uretilen = 0, tuketilen = 0, pistte = 0, elde = 0, tur = 0;
    long long uretilen_no = 0, diger_no = 0;

    for (int i = 0; i < gorevli_sayi; i++) {
        Gorevli *g = &gorevliler[i];
        if (g->kaynak == NULL) {
            uretilen += g->yaptigi;
            uretilen_no += g->yaptigi_no;
        } else if (g->hedef == NULL) {
            tuketilen += g->yaptigi;
            diger_no += g->yaptigi_no;
            tur += g->tur_toplam;
        }
        elde += g->elde;
        diger_no += g->elde_no;
    }
    for (int i = 0; i < pist_sayi; i++) {
        Pist *p = &pistler[i];
        for (int k = 0; k < p->adet; k++)
            diger_no += p->goz[(p->bas + k) % p->boy].no;
        pistte += p->adet;
    }

    printf("Üretilen: %ld batarya\n", uretilen);
    printf("Tüketilen: %ld batarya (%ld pistte, %ld elde kaldı)\n", tuketilen, pistte, elde);
    if (uretilen != tuketilen + pistte + elde)
        printf("  Batarya sayısı tutmuyor!\n");
    else if (uretilen_no != diger_no)
        printf("  Sayı tutuyor ama numaraların toplamı tutmuyor! (%lld / %lld)\n", uretilen_no, diger_no);
    else
        printf("  Kayıp batarya yok, numaraların toplamı da aynı (%lld)\n", uretilen_no);
    if (ihlal > 0)
        printf("  Piste %ld kere aynı anda iki kişi dokundu!\n", ihlal);

    printf("Verim: saniyede %.1f üretim, %.1f tüketim\n", uretilen / sn, tuketilen / sn);
    if (tur > 0)
        printf("Bir batarya ortalama %.2f kere pist değiştirdi\n", ortalama(tur, tuketilen));
}

static void pist_ozeti(double sn)
{
    for (int i = 0; i < pist_sayi; i++) {
        Pist *p = &pistler[i];
        double hiz = p->alinan / sn;
        double durus = ortalama(p->durus, p->alinan);

        printf("\n%s pisti (%d bataryalık)\n", p->ad, p->boy);
        printf("  %ld batarya kondu, %ld batarya alındı\n", p->konan, p->alinan);
        printf("  bir batarya ortalama %.2f ms bekledi\n", durus);
        // Little formülü: kuyruktaki sayı = geliş hızı x bekleme süresi
        printf("  pistte ortalama %.2f batarya vardı (Little formülü ile %.2f)\n",
               ortalama(p->gorulen, p->bakis), hiz * durus / 1000);
        if (p->alinma > 0)
            printf("  R%d kilidi %ld kere alındı, %ld tanesinde beklendi (%%%.1f), en çok %d kişi sıradaydı\n",
                   p->kilit_no, p->alinma, p->beklemeli,
                   100 * ortalama(p->beklemeli, p->alinma), p->en_uzun_sira);
    }
}

static void bekleme_ozeti(double gecen_ms)
{
    double yer = 0, batarya = 0, kilit = 0;
    long konan = 0, alinan = 0, alinma = 0;

    printf("\nBloke kalma süreleri (ms)\n");
    printf("        yer bekledi  batarya bekledi  kilit bekledi  toplam\n");
    for (int i = 0; i < gorevli_sayi; i++) {
        Gorevli *g = &gorevliler[i];
        double toplam = g->bekleme[YER] + g->bekleme[BATARYA] + g->bekleme[IZIN];

        printf("  %-4s %12.0f %16.0f %14.0f %7.0f  (%%%.1f)\n", g->ad, g->bekleme[YER],
               g->bekleme[BATARYA], g->bekleme[IZIN], toplam, 100 * toplam / gecen_ms);
        yer += g->bekleme[YER];
        batarya += g->bekleme[BATARYA];
        kilit += g->bekleme[IZIN];
    }

    for (int i = 0; i < pist_sayi; i++) {
        konan += pistler[i].konan;
        alinan += pistler[i].alinan;
        alinma += pistler[i].alinma;
    }
    printf("Ortalama bekleme: yer için %.2f ms, batarya için %.2f ms, kilit için %.3f ms\n",
           ortalama(yer, konan), ortalama(batarya, alinan), ortalama(kilit, alinma));
}

void ozet_yaz(double gecen_ms)
{
    struct rusage r;
    double cpu;

    getrusage(RUSAGE_SELF, &r);
    cpu = r.ru_utime.tv_sec * 1000.0 + r.ru_utime.tv_usec / 1000.0;
    cpu += r.ru_stime.tv_sec * 1000.0 + r.ru_stime.tv_usec / 1000.0;

    printf("\nSüre bitti, dronelar %.0f saniye çalıştı.\n\n", gecen_ms / 1000);
    bataryalari_say(gecen_ms / 1000);
    printf("CPU kullanımı: %%%.1f (tek çekirdek)\n", 100 * cpu / gecen_ms);
    pist_ozeti(gecen_ms / 1000);
    bekleme_ozeti(gecen_ms);
    kilitlenme_ozeti(gecen_ms / 60000);
}
