#ifndef BATARYA_H
#define BATARYA_H

// Teknisyenler (üretici) dolu bataryaları piste bırakıyor, dronelar (tüketici)
// gelip alıyor. Pist sınırlı tampon oluyor, batarya da üretilen sayı.
// Piste girmek için iniş izni (kilit) lazım, izin aynı anda tek kişide olabilir.

#include <pthread.h>
#include <semaphore.h>
#include <stdatomic.h>

#define EN_COK_PIST    8
#define EN_COK_GOREVLI 64
#define AD_BOY         16

typedef struct {
    long no;            // her bataryanın numarası farklı
    int tur;            // kaç kere başka piste aktarıldı
    double kondu;       // piste konduğu zaman
} Batarya;

typedef struct {
    char ad[AD_BOY];
    int kilit_no;       // A için R1, B için R2...
    int boy;
    Batarya *goz;       // dairesel dizi
    int bas, son;       // bas'tan alınıyor, son'a konuyor
    atomic_int adet;

    // slaytlardaki empty, full ve mutex
    sem_t bos;
    sem_t dolu;
    sem_t izin;

    // bu dördü pano kilidi alınmadan değiştirilmez
    int sahip;              // izin kimde (-1 ise kimsede değil)
    int sirada;             // izni kaç kişi bekliyor
    int en_uzun_sira;
    long alinma, beklemeli; // izin kaç kere alındı, kaçında beklemek gerekti

    atomic_int iceride;     // o an piste dokunan kişi sayısı

    // sondaki özet için
    long konan, alinan;
    double durus;           // bataryaların pistte bekleme süreleri toplamı
    long bakis, gorulen;    // hakemin bakma sayısı ve gördüğü batarya toplamı
} Pist;

// görevlinin o an ne beklediği
enum { BEKLEMIYOR, IZIN, YER, BATARYA, NEDEN_SAYISI };

// görevli dediğimiz teknisyen ya da drone, ikisi de aynı struct'ı kullanıyor
typedef struct {
    char ad[AD_BOY];
    int sira;               // gorevliler dizisindeki yeri
    int sure;               // ms
    Pist *kaynak;           // bataryayı aldığı pist, teknisyende NULL
    Pist *hedef;            // bataryayı koyduğu pist, son tüketicide NULL
    Pist *cift[2];          // iki izin birden alıyorsa sırası
    pthread_t is;

    // bunlar da pano kilidiyle değişiyor
    int neden;
    Pist *bekledigi;
    double bekleme_basi;
    int uyarildi;

    atomic_int birak;       // hakem 1 yaparsa elindeki izni bırakır
    int birakma;            // şimdiye kadar kaç kere bıraktı
    unsigned tohum;         // rand_r için

    atomic_long yaptigi;    // canlı ekran da okuyor

    // bunlara sadece kendisi yazıyor, iş bitince özet için okunuyor
    long long yaptigi_no;   // elinden geçen batarya numaralarının toplamı
    long tur_toplam;
    int elde;               // süre bittiğinde elinde batarya kaldı mı
    long elde_no;
    double bekleme[NEDEN_SAYISI];
} Gorevli;

extern Pist pistler[EN_COK_PIST];
extern int pist_sayi;
extern Gorevli gorevliler[EN_COK_GOREVLI];
extern int gorevli_sayi;

extern pthread_mutex_t pano;    // kim neyi bekliyor, izin kimde bilgisi için
extern atomic_int sure_bitti;   // süre bitince 1 oluyor
extern int sure_sn;
extern int izinsiz;             // 1 ise kilitler kullanılmaz (deneme için)
extern int canli;               // 1 ise durum ekranda çizilir

void *teknisyen(void *arg);
void *drone(void *arg);

#endif
