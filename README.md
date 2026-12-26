# Batarya

İşletim Sistemleri dersi dönem projesi. Teknisyenler dolu bataryaları piste
bırakıyor, dronelar gelip alıyor. Yani bildiğimiz üretici-tüketici problemi,
pist de sınırlı tampon. Piste girmek için iniş izni gerekiyor, izin aynı anda
tek kişide olabiliyor. Bir de hakem var, 100 ms'de bir kilitlenme olmuş mu diye
bakıyor, olmuşsa birine iznini bıraktırıyor.

## Nasıl çalışır

    make
    ./batarya planlar/1_sakin.txt

Sonuçlar ekrana, bütün olaylar `kayitlar` klasörüne yazılıyor.
`make deneyler` ödevdeki 5 deneyi sırayla çalıştırır, 5 dakika sürer.
Kayıt dosyaları büyük olduğu için buraya sadece özetleri ve 3. deneyin ilk 300
satırını koyduk.

Çalışırken pistleri görmek için sonuna `canli` yazın:

    ./batarya planlar/9_yavas.txt canli

Buradaki her # bir batarya, noktalar boş yer. 9_yavas'ta süreler uzun, takip
etmesi kolay. Kilitlenmeyi görmek için 3_kilitlenme ile de açılabilir.

Kilitler olmasaydı ne olurdu diye görmek için `izinsiz` yazın. Bu durumda
bataryalar kaybolabilir, sondaki özet bunu gösterir:

    ./batarya planlar/8_izinsiz.txt izinsiz

İki seçenek birlikte de yazılabilir. Yanlış yazılan seçenekte program hata
verip kapanır.

`planlar` klasöründe uçuş planları, yani ayar dosyaları var. Ödevdeki yazım
aynen geçerli, biz sadece şunu ekledik:

    P1=A,B

P1 önce A'nın sonra B'nin kilidini alsın demek. 3. deneyde kilitleri ters
sırada aldırmak için lazımdı.

## Kodda nereye bakmalı

Üretici `producer.c`, tüketici `consumer.c` içinde. Tamponun kendisi `pist.c`,
semafor ve kilit işleri `izin.c`. Kilitlenme tespiti `hakem.c` dosyasında,
canlı ekran `ekran.c`'de. Ayar dosyasını `plan.c` okuyor, log ve sondaki özet
`kayit.c`'de.

Kodda geçen isimler:

- pist: tampon
- batarya: üretilen sayı
- teknisyen: üretici (P1, P2...)
- drone: tüketici (C1, C2...)
- izin: pistin kilidi, ekranda R1, R2 diye yazıyor
- görevli: teknisyen ya da drone
- hakem: kilitlenmeyi arayan iş parçacığı
