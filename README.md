# İşletim Sistemleri Dönem Projesi

GitHub: https://github.com/tuanaacar/ETH

Üretici-tüketici problemi, sınırlı tamponlar ve kilitlenme tespiti.

## Derleme ve çalıştırma

Linux üzerinde GCC ve POSIX pthread kütüphanesi kullanılmıştır.

```sh
make
./proje configs/ornek.txt
./proje configs/deney1.txt
make clean
```

`configs` klasöründe raporda kullanılan beş deney ve örnek yapılandırma vardır. Her deney için çalışma süresi 60 saniyedir. Örnek yapılandırma 20 saniyedir. Deney 3'te `deadlock=C1,C2` satırı ile özel kilitlenme senaryosu açılır. Diğer deneylerde bu satır kullanılmaz.

Tamponlar A-Z harfleriyle, üreticiler P ve tüketiciler C ile başlayan kimliklerle belirtilir. Önce tampon tanımları, sonra bağlantılar, en son süreler yazılmalıdır. İş parçacığı süreleri milisaniye, `t` saniye cinsindendir. `A>C1>B` biçimi A'dan alıp B'ye aktaran tüketiciyi belirtir. Program sonunda iş parçacığı istatistikleri ve toplam sonuçlar yazılır. Log dosyaları `outputs` klasöründedir.

Kilitlenme kontrolü iki iş parçacığının ters sırada kilit istemesini tanır. Genel döngü tespiti yapılmamıştır. CPU kullanımı ölçülmemiştir. Ortalama bekleme süresi, kilit edinme ve koşul değişkeni bekleme olaylarının ortalamasıdır. Verim, toplam tüketilen öğe sayısının gerçek çalışma süresine bölünmesiyle bulunur.
