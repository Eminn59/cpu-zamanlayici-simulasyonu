# CPU Süreç Zamanlayıcı Simülasyonu

**Algoritma ve Programlama — Grup Ödevi**

Tek çekirdekli bir CPU'nun zamanlayıcısını C dilinde simüle eden program. Aynı süreç listesi sırayla **FCFS**, **SJF (kesintisiz)** ve **Round Robin** ile çalıştırılır; her algoritma için Gantt şeması, sonuç tablosu ve özet yazılır, en sonda üç algoritma ortalama bekleme süresine göre karşılaştırılır.

Kısıtlar: yalnızca `stdio.h`; `struct`, `malloc/free` yok. Süreç bilgileri paralel dizilerde tutulur.

## Grup üyesi

Tek kişilik grup: **Muhammed Emin Camcı**. Üç algoritmanın, ortak fonksiyonların, `main` ve karşılaştırma bölümünün tamamını yazdı.

| Bölüm | Fonksiyonlar |
|---|---|
| FCFS + Gantt | `fcfs`, `verileri_oku`, `sistemi_sifirla`, `baslik_yazdir`, `gantt_ekle`, `gantt_yazdir` |
| SJF + sonuçlar | `sjf`, `en_kisa_isi_sec`, `bitmemis_say`, `sonuc_tablosu_yazdir`, `ortalamalar`, `ozet_yazdir` |
| Round Robin | `round_robin`, `bosta_kontrol`, `calistir` |
| Ortak | `main`, `karsilastir` |

## Derleme ve çalıştırma

```sh
gcc -Wall -Wextra -o cpu_zamanlayici cpu_zamanlayici.c
./cpu_zamanlayici < girdi.txt
```

Windows (PowerShell):

```powershell
gcc -Wall -Wextra -o cpu_zamanlayici.exe cpu_zamanlayici.c
Get-Content girdi.txt | .\cpu_zamanlayici.exe
```

## Girdi biçimi

```
n                 (süreç sayısı, 1-20)
gelis1 cpu1       (P1)
gelis2 cpu2       (P2)
...
quantum           (Round Robin zaman dilimi)
```

Örnek (`girdi.txt`):

```
6
0 4
1 3
2 1
3 6
20 2
21 4
2
```

## Örnek çıktı (özet)

```
FCFS        : [P1 0-4] [P2 4-7] [P3 7-8] [P4 8-14] [BOS 14-20] [P5 20-22]
              [P6 22-26]                       ort. bekleme 2.33, bağlam değişimi 5
SJF         : [P1 0-4] [P3 4-5] [P2 5-8] [P4 8-14] [BOS 14-20] [P5 20-22]
              [P6 22-26]                       ort. bekleme 2.00, bağlam değişimi 5
Round Robin : [P1 0-2] [P2 2-4] [P3 4-5] [P4 5-7] [P1 7-9] [P2 9-10]
              [P4 10-12] [P4 12-14] [BOS 14-20] [P5 20-22] [P6 22-24] [P6 24-26]
                                               ort. bekleme 3.17, bağlam değişimi 8

En düşük ortalama bekleme: SJF (2.00)
```

## Kurallar

- **FCFS:** geliş zamanına göre (eşitse küçük numara önce), kesintisiz.
- **SJF:** CPU boşaldığında gelmiş süreçlerden CPU süresi en kısa olan; eşitlikte erken gelen, o da eşitse küçük numara.
- **Round Robin:** P1…Pn sırasıyla turlar; gelmiş ve bitmemiş süreç en fazla `quantum` kadar çalışır. Bir turda kimse çalışmazsa boşta kuralı uygulanır.
- **Boşta:** hazır süreç yoksa saat en erken gelişe ilerletilir, `[BOS a-b]` bloğu eklenir.
- **Bağlam değişimi:** eklenen süreç bloğu, önceki son süreç bloğundan farklı bir sürece aitse +1 (ilk blok ve boşta blokları sayılmaz).
- **Karşılaştırma eşitliği:** FCFS, SJF, Round Robin sırasıyla ilk olan.
