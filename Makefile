CC = gcc
CFLAGS = -std=gnu11 -Wall -Wextra -O2 -pthread
KAYNAK = $(wildcard src/*.c src/common/*.c)
BASLIK = $(wildcard src/*.h src/common/*.h)

batarya: $(KAYNAK) $(BASLIK)
	$(CC) $(CFLAGS) $(KAYNAK) -o batarya

# 5 deneyi sırayla çalıştırır, 5 dakika sürüyor
deneyler: batarya
	mkdir -p kayitlar
	./batarya planlar/1_sakin.txt | tee kayitlar/1_sakin_ozet.txt
	./batarya planlar/2_kalabalik.txt | tee kayitlar/2_kalabalik_ozet.txt
	./batarya planlar/3_kilitlenme.txt | tee kayitlar/3_kilitlenme_ozet.txt
	./batarya planlar/4_darbogaz.txt | tee kayitlar/4_darbogaz_ozet.txt
	./batarya planlar/5_dongu.txt | tee kayitlar/5_dongu_ozet.txt

# ödevde istenmeyen, karşılaştırmak için yaptığımız denemeler
ek_deneyler: batarya
	mkdir -p kayitlar
	./batarya planlar/6_ayni_sira.txt | tee kayitlar/6_ayni_sira_ozet.txt
	./batarya planlar/7_tuketen_yok.txt | tee kayitlar/7_tuketen_yok_ozet.txt
	./batarya planlar/8_izinsiz.txt | tee kayitlar/8_izinli_ozet.txt
	./batarya planlar/8_izinsiz.txt izinsiz | tee kayitlar/8_izinsiz_ozet.txt

# race condition var mı diye bakmak için (açılmazsa: setarch -R ./batarya_yaris ...)
batarya_yaris: $(KAYNAK) $(BASLIK)
	$(CC) $(CFLAGS) -g -fsanitize=thread $(KAYNAK) -o batarya_yaris

clean:
	rm -f batarya batarya_yaris

.PHONY: deneyler ek_deneyler clean
