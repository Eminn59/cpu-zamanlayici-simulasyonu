/*
 * Algoritma ve Programlama - Grup Odevi
 * CPU Surec Zamanlayici Simulasyonu (FCFS, SJF, Round Robin)
 *
 * Kurallar: yalnizca stdio.h, struct yok, malloc/free yok.
 * Surec bilgileri main icinde PARALEL DIZILER olarak tutulur:
 *   gelis[i], cpu[i], kalan[i], bitis[i]  ->  hepsi P(i+1) surecine aittir.
 *   Ayni indeks her zaman ayni sureci gosterir; diziler hicbir zaman ayri
 *   ayri siralanmaz (siralama gerekince ayri bir "sira" indeks dizisi kullanilir).
 *
 * Hazirlayan (tek kisilik grup):
 *   Muhammed Emin Camci
 *   Uc algoritma, ortak fonksiyonlar, main ve karsilastirma bolumunun
 *   tamamini yazdi.
 *
 * Derleme : gcc -Wall -Wextra -o cpu_zamanlayici cpu_zamanlayici.c
 * Calistir: ./cpu_zamanlayici < girdi.txt
 */

#include <stdio.h>

#define MAX_SUREC   20     /* en fazla surec sayisi                          */
#define MAX_CPU     50     /* bir surecin en fazla CPU suresi                */
#define MAX_BLOK    1100   /* Gantt'a eklenebilecek en fazla blok            */
#define SATIR_BLOK  6      /* Gantt'ta bir satirdaki en fazla blok sayisi    */
#define BOSTA       0      /* Gantt'ta bosta blogu icin kullanilan surec no  */

/* ------------------------------------------------------------------------
 * GLOBAL DEGISKENLER (izin verilen liste)
 * Bunlar "sistemin" durumudur: tek bir saat, tek bir Gantt semasi ve tek
 * bir baglam degisimi sayaci vardir. Neredeyse tum fonksiyonlar bunlara
 * eristigi icin global tutulmustur. Tehlikesi: her algoritma bunlari
 * degistirir; sistemi_sifirla() cagrilmazsa bir onceki algoritmanin
 * degerleri bir sonrakine tasinir.
 * ------------------------------------------------------------------------ */
int saat = 0;                      /* simulasyon saati                      */
int baglam_degisimi = 0;           /* baglam degisimi sayaci                */
int gantt_sayisi = 0;              /* Gantt'taki blok sayisi                */
int gantt_surec[MAX_BLOK];         /* blogun sureci (1..n), BOSTA ise 0     */
int gantt_bas[MAX_BLOK];           /* blogun baslangic zamani               */
int gantt_bit[MAX_BLOK];           /* blogun bitis zamani                   */


/* ========================================================================
 * ORTAK FONKSIYONLAR
 * ====================================================================== */

/*
 * Yazan: Muhammed Emin Camci
 * verileri_oku: Surec sayisini, her surecin gelis zamani ve CPU suresini,
 * en son da Round Robin zaman dilimini (quantum) okur.
 * Birden fazla sonuc (n ve quantum) POINTER parametrelerle dondurulur;
 * gelis[] ve cpu[] diziler oldugu icin zaten adresle gelir ve dogrudan doldurulur.
 * Basarili ise 1, hatali girdi varsa 0 dondurur.
 */
int verileri_oku(int gelis[], int cpu[], int *n, int *quantum)
{
    int i;

    if (scanf("%d", n) != 1 || *n < 1 || *n > MAX_SUREC) {
        printf("HATA: surec sayisi 1 ile %d arasinda olmali.\n", MAX_SUREC);
        return 0;
    }
    for (i = 0; i < *n; i++) {
        if (scanf("%d %d", &gelis[i], &cpu[i]) != 2) {
            printf("HATA: P%d icin gelis ve CPU suresi okunamadi.\n", i + 1);
            return 0;
        }
        if (gelis[i] < 0 || cpu[i] < 1 || cpu[i] > MAX_CPU) {
            printf("HATA: P%d icin gecersiz deger (gelis >= 0, 1 <= CPU <= %d).\n",
                   i + 1, MAX_CPU);
            return 0;
        }
    }
    if (scanf("%d", quantum) != 1 || *quantum < 1) {
        printf("HATA: zaman dilimi (quantum) en az 1 olmali.\n");
        return 0;
    }
    return 1;
}

/*
 * Yazan: Muhammed Emin Camci
 * sistemi_sifirla: Her algoritmadan once cagrilir. Global saati, baglam
 * degisimi sayacini ve Gantt sayacini sifirlar; kalan[] dizisini cpu[]
 * degerleriyle yeniden doldurur, bitis[] dizisini temizler.
 * kalan[] ve bitis[] adresle geldigi icin main'deki diziler degisir.
 * cpu[] const oldugu icin bu fonksiyon onu yanlislikla bozamaz.
 */
void sistemi_sifirla(const int cpu[], int kalan[], int bitis[], int n)
{
    int i;

    saat = 0;
    baglam_degisimi = 0;
    gantt_sayisi = 0;
    for (i = 0; i < n; i++) {
        kalan[i] = cpu[i];
        bitis[i] = 0;
    }
}

/*
 * Yazan: Muhammed Emin Camci
 * baslik_yazdir: Algoritmanin basligini numarasiyla yazar.
 * "sayac" STATIC LOKAL degiskendir: KAPSAMI sadece bu fonksiyondur (baska
 * hicbir fonksiyon onu goremez), ama OMRU programin tamamidir; deger
 * cagrilar arasinda kaybolmaz. Bu yuzden 1., 2., 3. diye artarak yazar.
 */
void baslik_yazdir(const char ad[])
{
    static int sayac = 0;

    sayac++;
    printf("\n==================================================\n");
    printf(" %d. ALGORITMA: %s\n", sayac, ad);
    printf("==================================================\n");
}

/*
 * Yazan: Muhammed Emin Camci
 * gantt_ekle: Gantt semasina [surec bas-bit] blogu ekler (surec = BOSTA
 * ise bosta blogudur). Eklenen blok bir surec blogu ise, kendinden onceki
 * son SUREC blogu (bosta bloklari atlanir) farkli bir surece aitse
 * baglam degisimi sayaci 1 artar. Ilk surec blogu ve bosta bloklari sayilmaz.
 * Parametreler degerle (by-value) gelir: fonksiyon sadece degerleri okur.
 */
void gantt_ekle(int surec, int bas, int bit)
{
    int k;

    if (gantt_sayisi >= MAX_BLOK) {
        printf("UYARI: Gantt semasi dolu, blok eklenemedi.\n");
        return;
    }
    if (surec != BOSTA) {
        k = gantt_sayisi - 1;
        while (k >= 0 && gantt_surec[k] == BOSTA) {   /* son surec blogunu bul */
            k--;
        }
        if (k >= 0 && gantt_surec[k] != surec) {
            baglam_degisimi++;
        }
    }
    gantt_surec[gantt_sayisi] = surec;
    gantt_bas[gantt_sayisi] = bas;
    gantt_bit[gantt_sayisi] = bit;
    gantt_sayisi++;
}

/*
 * Yazan: Muhammed Emin Camci
 * gantt_yazdir: Gantt semasini [P1 0-5] ve [BOS 18-20] bicimiyle yazar.
 * Her satirda en fazla SATIR_BLOK (6) blok bulunur.
 */
void gantt_yazdir(void)
{
    int k;

    printf("\nGantt semasi:\n");
    for (k = 0; k < gantt_sayisi; k++) {
        if (gantt_surec[k] == BOSTA) {
            printf("[BOS %d-%d]", gantt_bas[k], gantt_bit[k]);
        } else {
            printf("[P%d %d-%d]", gantt_surec[k], gantt_bas[k], gantt_bit[k]);
        }
        if ((k + 1) % SATIR_BLOK == 0 || k == gantt_sayisi - 1) {
            printf("\n");
        } else {
            printf(" ");
        }
    }
}

/*
 * Yazan: Muhammed Emin Camci
 * bosta_kontrol: O ana kadar gelmis ve bitmemis surec yoksa, saati bitmemis
 * sureclerin en erken gelis zamanina ilerletir ve Gantt'a bosta blogu ekler.
 * Saat ilerletildiyse 1, gerek yoksa (ya da bitmemis surec kalmadiysa) 0 dondurur.
 */
int bosta_kontrol(const int gelis[], const int kalan[], int n)
{
    int i;
    int en_erken = -1;

    for (i = 0; i < n; i++) {
        if (kalan[i] > 0) {
            if (gelis[i] <= saat) {
                return 0;                      /* hazir surec var, bosta yok */
            }
            if (en_erken == -1 || gelis[i] < en_erken) {
                en_erken = gelis[i];
            }
        }
    }
    if (en_erken == -1) {
        return 0;                              /* tum surecler bitmis */
    }
    gantt_ekle(BOSTA, saat, en_erken);
    saat = en_erken;
    return 1;
}

/*
 * Yazan: Muhammed Emin Camci
 * calistir: i indeksli sureci "sure" kadar calistirir: Gantt'a blok ekler,
 * saati ilerletir, kalan[i]'yi azaltir; surec bittiyse bitis[i]'ye saati yazar.
 * i ve sure DEGERLE gelir (kopyadir); kalan[] ve bitis[] ADRESLE gelir,
 * yani buradaki degisiklik main'deki dizileri degistirir.
 */
void calistir(int i, int sure, int kalan[], int bitis[])
{
    gantt_ekle(i + 1, saat, saat + sure);
    saat = saat + sure;
    kalan[i] = kalan[i] - sure;
    if (kalan[i] == 0) {
        bitis[i] = saat;
    }
}

/*
 * Yazan: Muhammed Emin Camci
 * bitmemis_say: Kalan suresi 0'dan buyuk olan surec sayisini dondurur.
 */
int bitmemis_say(const int kalan[], int n)
{
    int i;
    int adet = 0;

    for (i = 0; i < n; i++) {
        if (kalan[i] > 0) {
            adet++;
        }
    }
    return adet;
}


/* ========================================================================
 * ALGORITMALAR
 * ====================================================================== */

/*
 * Yazan: Muhammed Emin Camci
 * fcfs: First Come First Served. Surecler gelis zamanina gore, gelis esitse
 * numarasi kucuk olan once olacak sekilde siralanir ve bu sirayla kesintisiz
 * calisir. Paralel diziler BOZULMASIN diye gelis[]/cpu[] siralanmaz; yalnizca
 * lokal "sira" indeks dizisi siralanir (sira[k] = k. calisacak surecin indeksi).
 */
void fcfs(const int gelis[], int kalan[], int bitis[], int n)
{
    int sira[MAX_SUREC];
    int i, j, gecici;

    for (i = 0; i < n; i++) {
        sira[i] = i;
    }
    /* Ekleme siralamasi: kararli oldugu icin esit gelislerde numara sirasi korunur */
    for (i = 1; i < n; i++) {
        gecici = sira[i];
        j = i - 1;
        while (j >= 0 && gelis[sira[j]] > gelis[gecici]) {
            sira[j + 1] = sira[j];
            j--;
        }
        sira[j + 1] = gecici;
    }

    for (i = 0; i < n; i++) {
        bosta_kontrol(gelis, kalan, n);
        calistir(sira[i], kalan[sira[i]], kalan, bitis);
    }
}

/*
 * Yazan: Muhammed Emin Camci
 * en_kisa_isi_sec: Gelmis ve bitmemis surecler arasindan CPU suresi en kisa
 * olanin indeksini dondurur. Esitlikte gelis zamani erken olan, o da esitse
 * numarasi kucuk olan secilir. Uygun surec yoksa -1 dondurur.
 */
int en_kisa_isi_sec(const int gelis[], const int cpu[], const int kalan[], int n)
{
    int i;
    int secilen = -1;

    for (i = 0; i < n; i++) {
        if (kalan[i] > 0 && gelis[i] <= saat) {
            if (secilen == -1 ||
                cpu[i] < cpu[secilen] ||
                (cpu[i] == cpu[secilen] && gelis[i] < gelis[secilen])) {
                secilen = i;   /* i artan sirada gezildigi icin numara esitligi kendiliginden cozulur */
            }
        }
    }
    return secilen;
}

/*
 * Yazan: Muhammed Emin Camci
 * sjf: Shortest Job First (kesintisiz). CPU her bosaldiginda en kisa isi
 * secer ve sonuna kadar calistirir. Hazir surec yoksa bosta kurali uygulanir.
 */
void sjf(const int gelis[], const int cpu[], int kalan[], int bitis[], int n)
{
    int secilen;

    while (bitmemis_say(kalan, n) > 0) {
        bosta_kontrol(gelis, kalan, n);
        secilen = en_kisa_isi_sec(gelis, cpu, kalan, n);
        calistir(secilen, kalan[secilen], kalan, bitis);
    }
}

/*
 * Yazan: Muhammed Emin Camci
 * round_robin: Surecler P1, P2, ..., Pn sirasiyla turlar halinde dolasilir.
 * Sirasi gelen surec gelmis ve bitmemisse en fazla quantum kadar calisir,
 * degilse atlanir. Bir turda hic surec calismadiysa bosta kurali uygulanir
 * ve yeni tur P1'den baslar.
 */
void round_robin(const int gelis[], int kalan[], int bitis[], int n, int quantum)
{
    int i, sure, calisan_var;

    while (bitmemis_say(kalan, n) > 0) {
        calisan_var = 0;
        for (i = 0; i < n; i++) {
            if (kalan[i] > 0 && gelis[i] <= saat) {
                sure = kalan[i] < quantum ? kalan[i] : quantum;
                calistir(i, sure, kalan, bitis);
                calisan_var = 1;
            }
        }
        if (!calisan_var) {
            bosta_kontrol(gelis, kalan, n);
        }
    }
}


/* ========================================================================
 * SONUCLAR
 * ====================================================================== */

/*
 * Yazan: Muhammed Emin Camci
 * sonuc_tablosu_yazdir: Her surec icin numara, gelis, CPU, bitis, donus
 * (bitis - gelis) ve bekleme (donus - CPU) degerlerini surec numarasi
 * sirasiyla yazar.
 */
void sonuc_tablosu_yazdir(const int gelis[], const int cpu[], const int bitis[], int n)
{
    int i, donus;

    printf("\nSurec  Gelis  CPU  Bitis  Donus  Bekleme\n");
    printf("-----  -----  ---  -----  -----  -------\n");
    for (i = 0; i < n; i++) {
        donus = bitis[i] - gelis[i];
        printf("P%-4d  %5d  %3d  %5d  %5d  %7d\n",
               i + 1, gelis[i], cpu[i], bitis[i], donus, donus - cpu[i]);
    }
}

/*
 * Yazan: Muhammed Emin Camci
 * ortalamalar: Ortalama bekleme ve ortalama donus suresini hesaplar.
 * return ile tek bir deger dondurulebildigi icin IKI sonuc POINTER
 * parametrelerle verilir: fonksiyon *ort_bekleme ve *ort_donus adreslerine
 * yazar, cagiran taraftaki degiskenler dogrudan dolar.
 */
void ortalamalar(const int gelis[], const int cpu[], const int bitis[], int n,
                 double *ort_bekleme, double *ort_donus)
{
    int i, donus;
    int toplam_bekleme = 0;
    int toplam_donus = 0;

    for (i = 0; i < n; i++) {
        donus = bitis[i] - gelis[i];
        toplam_donus += donus;
        toplam_bekleme += donus - cpu[i];
    }
    *ort_bekleme = (double)toplam_bekleme / n;
    *ort_donus = (double)toplam_donus / n;
}

/*
 * Yazan: Muhammed Emin Camci
 * ozet_yazdir: Ortalama bekleme, ortalama donus (virgulden sonra 2 basamak)
 * ve baglam degisimi sayisini yazar. Degerler degerle (kopya) gelir.
 */
void ozet_yazdir(double ort_bekleme, double ort_donus)
{
    printf("\nOrtalama bekleme suresi : %.2f\n", ort_bekleme);
    printf("Ortalama donus suresi   : %.2f\n", ort_donus);
    printf("Baglam degisimi sayisi  : %d\n", baglam_degisimi);
}

/*
 * Yazan: Muhammed Emin Camci
 * karsilastir: Uc algoritmanin ortalama bekleme surelerini yan yana yazar ve
 * en dusugunu belirtir. Esitlikte FCFS, SJF, Round Robin sirasiyla ilk olan
 * secilir (bu yuzden karsilastirmada < kullanilir, <= degil).
 */
void karsilastir(const double ort_bekleme[], int adet)
{
    const char *adlar[3] = { "FCFS", "SJF", "Round Robin" };
    int i;
    int en_iyi = 0;

    printf("\n==================================================\n");
    printf(" KARSILASTIRMA (ortalama bekleme suresi)\n");
    printf("==================================================\n");
    for (i = 0; i < adet; i++) {
        printf("%s: %.2f", adlar[i], ort_bekleme[i]);
        printf(i < adet - 1 ? "   |   " : "\n");
        if (ort_bekleme[i] < ort_bekleme[en_iyi]) {
            en_iyi = i;
        }
    }
    printf("En dusuk ortalama bekleme: %s (%.2f)\n", adlar[en_iyi], ort_bekleme[en_iyi]);
}


/* ========================================================================
 * MAIN
 * ====================================================================== */

/*
 * Yazan: Muhammed Emin Camci
 * main: Verileri bir kez okur; ayni veriyi sirayla FCFS, SJF ve Round Robin
 * ile calistirir (her birinden once sistemi sifirlar), sonuclari yazar ve
 * en sonda uc algoritmayi karsilastirir. Surec dizileri burada LOKAL tutulur
 * ve fonksiyonlara parametreyle verilir.
 */
int main(void)
{
    int gelis[MAX_SUREC], cpu[MAX_SUREC], kalan[MAX_SUREC], bitis[MAX_SUREC];
    int n, quantum, alg;
    double ort_bekleme[3], ort_donus;
    const char *adlar[3] = { "FCFS", "SJF (kesintisiz)", "Round Robin" };

    if (!verileri_oku(gelis, cpu, &n, &quantum)) {
        return 1;
    }
    printf("Surec sayisi: %d, zaman dilimi (quantum): %d\n", n, quantum);

    for (alg = 0; alg < 3; alg++) {
        sistemi_sifirla(cpu, kalan, bitis, n);
        baslik_yazdir(adlar[alg]);

        if (alg == 0) {
            fcfs(gelis, kalan, bitis, n);
        } else if (alg == 1) {
            sjf(gelis, cpu, kalan, bitis, n);
        } else {
            round_robin(gelis, kalan, bitis, n, quantum);
        }

        gantt_yazdir();
        sonuc_tablosu_yazdir(gelis, cpu, bitis, n);
        ortalamalar(gelis, cpu, bitis, n, &ort_bekleme[alg], &ort_donus);
        ozet_yazdir(ort_bekleme[alg], ort_donus);
    }

    karsilastir(ort_bekleme, 3);
    return 0;
}
