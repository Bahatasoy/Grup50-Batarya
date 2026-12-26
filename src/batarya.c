#define _GNU_SOURCE     // pthread_tryjoin_np için gerekli
#include "batarya.h"
#include "izin.h"
#include "plan.h"
#include "pist.h"
#include "kayit.h"
#include "hakem.h"
#include "ekran.h"
#include "common/utils.h"
#include <stdio.h>
#include <string.h>

atomic_int sure_bitti;
int izinsiz;
int canli;

int main(int argc, char *argv[])
{
    pthread_t hakem_is;
    int uretici = 0;

    if (argc < 2)
        hata_ver("ayar dosyasını yazmadınız. Örnek: ./batarya planlar/1_sakin.txt");
    // plan dosyasından sonra yazılan seçenekler, ikisi birlikte de olabilir
    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "izinsiz") == 0)
            izinsiz = 1;    // kilitler olmasa ne olurdu diye görmek için
        else if (strcmp(argv[i], "canli") == 0)
            canli = 1;
        else
            hata_ver("'%s' diye bir seçenek yok. Seçenekler: canli, izinsiz", argv[i]);
    }
    if (izinsiz)
        printf("Kilitler kapalı, sonuçlar yanlış çıkabilir.\n");

    setvbuf(stdout, NULL, _IOLBF, 0);   // tee ile dosyaya yazarken geç gelmesin
    plan_oku(argv[1]);
    kayit_ac(argv[1]);

    for (int i = 0; i < gorevli_sayi; i++)
        if (gorevliler[i].kaynak == NULL)
            uretici++;
    printf("%d üretici, %d tüketici var.\n", uretici, gorevli_sayi - uretici);
    for (int i = 0; i < pist_sayi; i++)
        printf("%s pisti %d bataryalık, kilidi R%d\n",
               pistler[i].ad, pistler[i].boy, pistler[i].kilit_no);
    printf("Uçuşlar başladı, %d saniye sürecek...\n", sure_sn);

    uyandirmayi_kur();
    double basla = simdi_ms();
    for (int i = 0; i < gorevli_sayi; i++) {
        Gorevli *g = &gorevliler[i];
        int sonuc;

        if (g->kaynak == NULL)
            sonuc = pthread_create(&g->is, NULL, teknisyen, g);
        else
            sonuc = pthread_create(&g->is, NULL, drone, g);
        if (sonuc != 0)
            hata_ver("%s iş parçacığı oluşturulamadı", g->ad);
    }
    if (pthread_create(&hakem_is, NULL, hakem, NULL) != 0)
        hata_ver("hakem oluşturulamadı");

    if (canli)
        canli_izle(sure_sn);
    else
        uyu_ms(sure_sn * 1000);
    sure_bitti = 1;
    double gecen = simdi_ms() - basla;

    // Semaforda bekleyen kişi sürenin bittiğini göremiyor, çıkana kadar uyandırıyoruz
    for (int i = 0; i < gorevli_sayi; i++) {
        while (pthread_tryjoin_np(gorevliler[i].is, NULL) != 0) {
            uyandir(&gorevliler[i]);
            uyu_ms(1);
        }
    }
    pthread_join(hakem_is, NULL);

    ozet_yaz(gecen);
    kayit_kapat();
    for (int i = 0; i < pist_sayi; i++)
        pist_kaldir(&pistler[i]);
    return 0;
}
