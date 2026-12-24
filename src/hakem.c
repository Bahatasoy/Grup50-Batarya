// Kilitlenme tespiti. Hakem iş parçacığı 100 ms'de bir panoya bakıyor.
//
// Yöntem 7. bölümdeki tespit algoritmasından:
//  1) Beklemeyen herkesi "ilerler" diye işaretle
//  2) İşaretli birini bekleyenleri de işaretle, yeni işaretlenen kalmayana kadar
//  3) Sonunda işaretlenmeyen varsa onlar kilitlenmiştir
//
// Sadece döngüye bakmak yetmiyor, slayt 7.12'de döngü var ama kilitlenme yok.

#include "hakem.h"
#include "batarya.h"
#include "kayit.h"
#include "izin.h"
#include "common/utils.h"
#include <stdio.h>
#include <string.h>

#define HAKEM_MS      100
#define UZUN_BEKLEME  1000   // ms
#define EKRANA_EN_COK 3     // fazlası sadece uçuş kaydına yazılıyor

static int kilitlenme_sayisi;
static char son_dongu[DONGU_YAZISI];
static double kilitlenme_suresi;    // kilitlenmelerin bulunana kadar geçen süreleri toplamı
static int cozulemedi;
static int ilerler[EN_COK_GOREVLI];

// g'nin beklediği şeyi y verebilir mi
static int verebilir(Gorevli *y, Gorevli *g)
{
    if (y == g)
        return 0;
    if (g->neden == IZIN)
        return g->bekledigi->sahip == y->sira;
    if (g->neden == YER)
        return y->kaynak == g->bekledigi;   // o pistten alan kişi yer açar
    return y->hedef == g->bekledigi;        // o piste koyan kişi batarya getirir
}

static int ilerleyebilir(Gorevli *g, double simdi)
{
    Pist *p = g->bekledigi;
    int hazir = 0;
    int kisi = 0;

    if (g->neden == BEKLEMIYOR)
        return 1;
    if (g->neden == IZIN && p->sahip == -1)
        return 1;

    // Batarya gelmiş ama drone daha uyanmamış olabilir. Yanlış alarm
    // vermemek için semafora ve ne zamandır beklediğine de bakıyoruz.
    if (g->neden == YER)
        sem_getvalue(&p->bos, &hazir);
    if (g->neden == BATARYA)
        sem_getvalue(&p->dolu, &hazir);
    if (hazir > 0)
        return 1;
    if (g->neden != IZIN && simdi - g->bekleme_basi < HAKEM_MS)
        return 1;

    for (int i = 0; i < gorevli_sayi; i++) {
        if (verebilir(&gorevliler[i], g)) {
            kisi++;
            if (ilerler[i])
                return 1;
        }
    }
    // kimse veremiyorsa ayar dosyası eksiktir, kilitlenme sayılmaz
    return kisi == 0;
}

// Kilitlenen birinden başlayıp kimi beklediğine, sonra onun kimi beklediğine
// gidiyoruz. Aynı kişiye ikinci kere gelince döngüyü bulmuş oluyoruz.
static int donguyu_bul(int kisi, int dongu[])
{
    int yol[EN_COK_GOREVLI];
    int kacinci[EN_COK_GOREVLI];
    int n = 0;

    for (int i = 0; i < gorevli_sayi; i++)
        kacinci[i] = -1;

    while (kacinci[kisi] == -1) {
        kacinci[kisi] = n;
        yol[n] = kisi;
        n++;
        for (int i = 0; i < gorevli_sayi; i++) {
            if (!ilerler[i] && verebilir(&gorevliler[i], &gorevliler[kisi])) {
                kisi = i;
                break;
            }
        }
    }

    // baştaki kısım döngüye dahil olmayabilir, onu atla
    int boy = 0;
    for (int i = kacinci[kisi]; i < n; i++)
        dongu[boy++] = yol[i];
    return boy;
}

// Ekrana yazılacak hali: P1 -> R2 -> P3 -> R1 -> P1
static void donguyu_yaz(int dongu[], int boy, char *yazi)
{
    char parca[80];

    yazi[0] = '\0';
    for (int i = 0; i < boy; i++) {
        Gorevli *g = &gorevliler[dongu[i]];
        if (g->neden == IZIN)
            sprintf(parca, "%s -> R%d -> ", g->ad, g->bekledigi->kilit_no);
        else if (g->neden == YER)
            sprintf(parca, "%s -> %s pistinde yer -> ", g->ad, g->bekledigi->ad);
        else
            sprintf(parca, "%s -> %s pistinde batarya -> ", g->ad, g->bekledigi->ad);
        strcat(yazi, parca);
    }
    strcat(yazi, gorevliler[dongu[0]].ad);
}

static int kilidi_var_mi(Gorevli *g)
{
    for (int i = 0; i < pist_sayi; i++)
        if (pistler[i].sahip == g->sira)
            return 1;
    return 0;
}

// Döngüyü bozmak için bir kişi kilidini bırakacak. Hep aynı kişi
// seçilmesin diye en az bırakmış olanı alıyoruz.
static Gorevli *kurban_sec(int dongu[], int boy)
{
    Gorevli *kurban = NULL;

    for (int i = 0; i < boy; i++) {
        Gorevli *g = &gorevliler[dongu[i]];
        if (g->neden != IZIN || !kilidi_var_mi(g))
            continue;
        if (kurban == NULL || g->birakma < kurban->birakma)
            kurban = g;
    }
    return kurban;
}

static void kilitlenme_var(int kisi, double simdi)
{
    int dongu[EN_COK_GOREVLI] = {0};
    char *yazi = son_dongu;
    char bekleyenler[EN_COK_GOREVLI * (AD_BOY + 1)] = "";
    double basladi = 0;

    int boy = donguyu_bul(kisi, dongu);
    Gorevli *kurban = kurban_sec(dongu, boy);

    // aynı kilitlenmeyi iki kere sayma
    if (kurban != NULL && kurban->birak) {
        uyandir(kurban);    // önceki sinyali kaçırmış, tekrar gönder
        return;
    }
    if (kurban == NULL && cozulemedi)
        return;

    donguyu_yaz(dongu, boy, yazi);
    for (int i = 0; i < gorevli_sayi; i++) {
        if (!ilerler[i]) {
            strcat(bekleyenler, " ");
            strcat(bekleyenler, gorevliler[i].ad);
        }
    }

    // döngüye en son giren kişi beklemeye başlayınca kilitlenme oluşmuştur
    for (int i = 0; i < boy; i++)
        if (gorevliler[dongu[i]].bekleme_basi > basladi)
            basladi = gorevliler[dongu[i]].bekleme_basi;

    kilitlenme_sayisi++;
    kilitlenme_suresi += simdi - basladi;
    int ekrana = !canli && kilitlenme_sayisi <= EKRANA_EN_COK;

    kayda_yaz("hakem", "KİLİTLENME %d: %s", kilitlenme_sayisi, yazi);
    kayda_yaz("hakem", "bloke olanlar:%s", bekleyenler);
    if (ekrana) {
        printf("\nKilitlenme oldu (%.2f sn): %s\n", simdi / 1000, yazi);
        printf("  bloke olanlar:%s\n", bekleyenler);
    }

    if (kurban != NULL) {
        kurban->birakma++;
        kurban->birak = 1;
        uyandir(kurban);
        kayda_yaz("hakem", "%s kilidini bırakacak", kurban->ad);
        if (ekrana)
            printf("  çözmek için %s kilidini bırakıyor\n", kurban->ad);
    } else {
        // herkes yer ya da batarya bekliyorsa bırakılacak kilit olmuyor
        cozulemedi = 1;
        if (ekrana)
            printf("  kimsede bırakılacak kilit yok, çözülemedi\n");
    }
    if (ekrana && kilitlenme_sayisi == EKRANA_EN_COK)
        printf("\nBundan sonraki kilitlenmeler sadece uçuş kaydına yazılacak.\n");
}

static void kilitlenme_ara(double simdi)
{
    int degisti = 1;

    memset(ilerler, 0, sizeof(ilerler));
    while (degisti) {
        degisti = 0;
        for (int i = 0; i < gorevli_sayi; i++) {
            if (!ilerler[i] && ilerleyebilir(&gorevliler[i], simdi)) {
                ilerler[i] = 1;
                degisti = 1;
            }
        }
    }

    for (int i = 0; i < gorevli_sayi; i++) {
        if (!ilerler[i]) {
            kilitlenme_var(i, simdi);
            return;
        }
    }
    cozulemedi = 0;
}

// Kaynak çekişmesi (aynı kilidi bekleyen birden çok kişi)
static void cekisme_ara(void)
{
    for (int i = 0; i < pist_sayi; i++)
        if (pistler[i].sirada >= 2)
            kayda_yaz("hakem", "çekişme var, R%d kilidini %d kişi bekliyor",
                        pistler[i].kilit_no, pistler[i].sirada);
}

// 1 saniyeden uzun bekleyen olursa bir kere yaz
static void bloke_ara(double simdi)
{
    for (int i = 0; i < gorevli_sayi; i++) {
        Gorevli *g = &gorevliler[i];
        if (g->neden == BEKLEMIYOR || g->uyarildi || simdi - g->bekleme_basi < UZUN_BEKLEME)
            continue;

        g->uyarildi = 1;
        if (g->neden == IZIN)
            kayda_yaz("hakem", "%s 1 saniyedir bloke, R%d kilidini bekliyor", g->ad, g->bekledigi->kilit_no);
        else if (g->neden == YER)
            kayda_yaz("hakem", "%s 1 saniyedir bloke, %s pisti dolu", g->ad, g->bekledigi->ad);
        else
            kayda_yaz("hakem", "%s 1 saniyedir bloke, %s pisti boş", g->ad, g->bekledigi->ad);
    }
}

void *hakem(void *arg)
{
    (void)arg;

    while (!sure_bitti) {
        uyu_ms(HAKEM_MS);

        // pistte ortalama kaç batarya duruyor, özet için
        for (int i = 0; i < pist_sayi; i++) {
            pistler[i].bakis++;
            pistler[i].gorulen += pistler[i].adet;
        }

        pthread_mutex_lock(&pano);
        double simdi = simdi_ms();
        kilitlenme_ara(simdi);
        cekisme_ara();
        bloke_ara(simdi);
        pthread_mutex_unlock(&pano);
    }
    return NULL;
}

// canlı ekran için
int son_durum(char *yazi)
{
    int kac;

    pthread_mutex_lock(&pano);
    strcpy(yazi, son_dongu);
    kac = kilitlenme_sayisi;
    pthread_mutex_unlock(&pano);
    return kac;
}

void kilitlenme_ozeti(double dakika)
{
    if (kilitlenme_sayisi == 0) {
        printf("\nKilitlenme olmadı.\n");
        return;
    }
    printf("\nKilitlenme sayısı: %d (dakikada %.0f)\n", kilitlenme_sayisi, kilitlenme_sayisi / dakika);
    printf("  hakem ortalama %.0f ms içinde fark etti\n", kilitlenme_suresi / kilitlenme_sayisi);
    for (int i = 0; i < gorevli_sayi; i++)
        if (gorevliler[i].birakma > 0)
            printf("  %s %d kere kilidini bıraktı\n", gorevliler[i].ad, gorevliler[i].birakma);
}
