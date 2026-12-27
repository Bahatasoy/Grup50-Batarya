// Uçuş planını (ayar dosyası) okur. Örnek satırlar:
//   A[5]      5 bataryalık A pisti
//   t:60      60 saniye çalış
//   P1>A      P1 üretip A'ya koyar
//   A>C1      C1, A'dan alıp tüketir
//   B>C3>A    C3, B'den alıp A'ya koyar
//   P1:10     P1 10 ms'de bir üretir
//   P1=A,B    P1 önce A'nın, sonra B'nin kilidini alır (bunu biz ekledik, 3. deney için)

#include "plan.h"
#include "pist.h"
#include "common/utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define VARSAYILAN_SURE 10

Pist pistler[EN_COK_PIST];
int pist_sayi;
Gorevli gorevliler[EN_COK_GOREVLI];
int gorevli_sayi;
int sure_sn;

static int satir_no;    // hata mesajlarında göstermek için

static Pist *pist_bul(const char *ad)
{
    for (int i = 0; i < pist_sayi; i++)
        if (strcmp(pistler[i].ad, ad) == 0)
            return &pistler[i];
    return NULL;
}

// pist_bul gibi ama pist yoksa hata verir
static Pist *pist_getir(const char *ad)
{
    Pist *p = pist_bul(ad);

    if (p == NULL)
        hata_ver("%d. satırda %s tamponu kullanılmış ama tanımı yok", satir_no, ad);
    return p;
}

static void ad_kontrol(const char *ad)
{
    if (strlen(ad) == 0 || strlen(ad) >= AD_BOY)
        hata_ver("%d. satırdaki isim boş ya da çok uzun", satir_no);
}

// Listede varsa onu döndürür, yoksa yeni kayıt açar.
// (P1:10 satırı P1>A satırından önce yazılmış olabilir)
static Gorevli *gorevli_getir(const char *ad)
{
    for (int i = 0; i < gorevli_sayi; i++)
        if (strcmp(gorevliler[i].ad, ad) == 0)
            return &gorevliler[i];

    ad_kontrol(ad);
    if (gorevli_sayi == EN_COK_GOREVLI)
        hata_ver("en fazla %d iş parçacığı yazılabilir", EN_COK_GOREVLI);

    Gorevli *g = &gorevliler[gorevli_sayi];
    strcpy(g->ad, ad);
    g->sira = gorevli_sayi;
    g->sure = -1;       // henüz yazılmadı
    g->tohum = gorevli_sayi + 1;
    gorevli_sayi++;
    return g;
}

static int sayiya_cevir(const char *yazi, int en_az)
{
    char *son;
    long n = strtol(yazi, &son, 10);

    // atoi kullanınca "10x" yazısını da kabul ediyor
    if (yazi[0] == '\0' || *son != '\0' || n < en_az || n > 1000000)
        hata_ver("%d. satırdaki '%s' uygun bir sayı değil", satir_no, yazi);
    return n;
}

// Yazıyı işaretin olduğu yerden ikiye böler, sağ tarafı döndürür
static char *bol(char *yazi, char isaret)
{
    char *yer = strchr(yazi, isaret);

    if (yer == NULL)
        return NULL;
    *yer = '\0';
    return yer + 1;
}

// Yorumu ve boşlukları siler
static void temizle(char *satir)
{
    char *yorum = strstr(satir, "//");
    int j = 0;

    if (yorum != NULL)
        *yorum = '\0';
    for (int i = 0; satir[i] != '\0'; i++) {
        if (!isspace((unsigned char)satir[i])) {
            satir[j] = satir[i];
            j++;
        }
    }
    satir[j] = '\0';
}

// A[5]
static void pist_satiri(char *satir)
{
    char *boy = bol(satir, '[');
    char *kalan = bol(boy, ']');

    if (kalan == NULL || kalan[0] != '\0')
        hata_ver("%d. satır yanlış, tampon A[5] gibi yazılmalı", satir_no);
    ad_kontrol(satir);
    if (pist_bul(satir) != NULL)
        hata_ver("%s tamponu iki kere yazılmış (%d. satır)", satir, satir_no);
    if (pist_sayi == EN_COK_PIST)
        hata_ver("en fazla %d tampon yazılabilir", EN_COK_PIST);

    pist_kur(&pistler[pist_sayi], satir, sayiya_cevir(boy, 1));
    pistler[pist_sayi].kilit_no = pist_sayi + 1;
    pist_sayi++;
}

// P1>A, A>C1 ya da B>C3>A
static void bag_satiri(char *satir)
{
    char *ikinci = bol(satir, '>');
    char *ucuncu = bol(ikinci, '>');
    Pist *kaynak = NULL, *hedef = NULL;
    char *ad;

    if (ucuncu != NULL) {
        kaynak = pist_getir(satir);
        ad = ikinci;
        hedef = pist_getir(ucuncu);
    } else if (pist_bul(satir) != NULL) {
        kaynak = pist_bul(satir);
        ad = ikinci;
    } else {
        ad = satir;
        hedef = pist_getir(ikinci);
    }

    if (pist_bul(ad) != NULL)
        hata_ver("%d. satırda iş parçacığı yok, iki tampon birbirine bağlanmış", satir_no);
    Gorevli *g = gorevli_getir(ad);
    if (g->kaynak != NULL || g->hedef != NULL)
        hata_ver("%s iki kere bağlanmış (%d. satır)", ad, satir_no);
    g->kaynak = kaynak;
    g->hedef = hedef;
}

// t:60 ya da P1:10
static void sure_satiri(char *satir)
{
    char *sure = bol(satir, ':');

    if (strcmp(satir, "t") == 0)
        sure_sn = sayiya_cevir(sure, 1);
    else
        gorevli_getir(satir)->sure = sayiya_cevir(sure, 0);
}

// P1=A,B
static void kilit_satiri(char *satir)
{
    char *ilk = bol(satir, '=');
    char *ikinci = bol(ilk, ',');

    if (ikinci == NULL || strcmp(ilk, ikinci) == 0)
        hata_ver("%d. satırda iki farklı tampon olmalı, P1=A,B gibi", satir_no);

    Gorevli *g = gorevli_getir(satir);
    g->cift[0] = pist_getir(ilk);
    g->cift[1] = pist_getir(ikinci);
}

static void satiri_isle(char *satir)
{
    if (strchr(satir, '>'))
        bag_satiri(satir);
    else if (strchr(satir, '='))
        kilit_satiri(satir);
    else if (strchr(satir, ':'))
        sure_satiri(satir);
    else
        hata_ver("%d. satır anlaşılmadı: %s", satir_no, satir);
}

static int kilidini_aliyor_mu(Gorevli *g, Pist *p)
{
    return p == NULL || p == g->cift[0] || p == g->cift[1];
}

// Dosya okunduktan sonra eksik var mı diye bakar
static void eksik_var_mi(void)
{
    if (sure_sn == 0)
        hata_ver("çalışma süresi yazılmamış (t:60 gibi)");
    if (gorevli_sayi < 3)
        hata_ver("en az 3 iş parçacığı olmalı, dosyada %d tane var", gorevli_sayi);

    for (int i = 0; i < gorevli_sayi; i++) {
        Gorevli *g = &gorevliler[i];

        if (g->kaynak == NULL && g->hedef == NULL)
            hata_ver("%s hiçbir tampona bağlanmamış", g->ad);

        // süresi yazılmayan görevli hata vermesin, varsayılan süreyi alsın
        if (g->sure == -1) {
            g->sure = VARSAYILAN_SURE;
            printf("%s için süre yazılmamış, %d ms kabul edildi.\n", g->ad, g->sure);
        }

        // iki kilit alan kişi, kullandığı pistin kilidini de almış olmalı
        if (g->cift[0] != NULL && (!kilidini_aliyor_mu(g, g->kaynak) || !kilidini_aliyor_mu(g, g->hedef)))
            hata_ver("%s kullandığı tamponun kilidini almıyor", g->ad);
    }
}

void plan_oku(const char *yol)
{
    char satir[1024];
    FILE *f = fopen(yol, "r");

    if (f == NULL)
        hata_ver("%s bulunamadı, dosya adını kontrol edin", yol);

    // Önce sadece pistleri okuyoruz. P1>A satırına gelince
    // A'nın pist olduğunu biliyor olmamız lazım.
    for (satir_no = 1; fgets(satir, sizeof(satir), f); satir_no++) {
        temizle(satir);
        if (strchr(satir, '['))
            pist_satiri(satir);
    }

    rewind(f);
    for (satir_no = 1; fgets(satir, sizeof(satir), f); satir_no++) {
        temizle(satir);
        if (satir[0] != '\0' && !strchr(satir, '['))
            satiri_isle(satir);
    }

    fclose(f);
    eksik_var_mi();
}
