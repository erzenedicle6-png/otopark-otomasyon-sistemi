# Otopark Otomasyon Sistemi - Backend

C++17 (cpp-httplib + nlohmann/json) ile yazılmış, Cloud Code / Skaffold
üzerinden minikube ya da GKE'de doğrudan çalıştırılabilen bir REST API.

## Proje Yapısı

```
otopark-otomasyon/
├── CMakeLists.txt        # Bağımlılıkları FetchContent ile çeken build dosyası
├── Dockerfile             # Çok aşamalı (multi-stage) build
├── skaffold.yaml          # Cloud Code'un otomatik algıladığı Skaffold config
├── src/
│   └── main.cpp           # API kodu
└── k8s/
    ├── deployment.yaml
    └── service.yaml
```

## API Uç Noktaları

| Metod | Yol                     | Açıklama                                   |
|-------|-------------------------|---------------------------------------------|
| GET   | `/health`                | Liveness/Readiness probe için sağlık kontrolü |
| GET   | `/api/v1/park/durum`     | Kapasite / doluluk durumu                   |
| POST  | `/api/v1/park/giris`     | Araç girişi (kapasite kontrolü dahil)       |
| POST  | `/api/v1/park/cikis`     | Araç çıkışı ve ücret hesaplama              |

### Örnek istek - Giriş

```json
POST /api/v1/park/giris
{
  "plaka": "34ABC34",
  "aracTipi": "OTOMOBIL"
}
```

Kapasite doluysa API `409 Conflict` döner:
```json
{ "hata": "Otopark dolu, arac girisine izin verilmiyor" }
```

### Örnek istek - Çıkış

```json
POST /api/v1/park/cikis
{ "plaka": "34ABC34" }
```

Yanıt:
```json
{
  "mesaj": "Cikis basarili",
  "plaka": "34ABC34",
  "aracTipi": "OTOMOBIL",
  "gecenSureDakika": 42,
  "ucret": 6.75
}
```

## Ücretlendirme Mantığı

- İlk **15 dakika ücretsiz**.
- Sonrasında araç tipine göre **saatlik tarifenin dakika karşılığı** kadar
  ücret işler (`src/main.cpp` içindeki `ucretHesapla` fonksiyonu):
  - Otomobil: 15 TL/saat
  - SUV: 25 TL/saat

Tarifeyi değiştirmek isterseniz `OtoparkYonetici::ucretHesapla` içindeki
sabitleri güncellemeniz yeterli.

## Kapasite Kontrolü

`TOTAL_CAPACITY` ortam değişkeni ile ayarlanır (varsayılan: 50).
`k8s/deployment.yaml` içinden değiştirebilirsiniz.

## Cloud Code ile Çalıştırma

1. VS Code / JetBrains'te Cloud Code eklentisini açın.
2. Proje kökünde `skaffold.yaml` bulunduğu için Cloud Code projeyi otomatik
   tanır.
3. Komut paletinden **"Cloud Code: Run on Kubernetes"** ya da
   **"Cloud Code: Debug on Kubernetes"** seçin.
4. Hedef olarak minikube (yerel) ya da bağlı bir GKE cluster'ı seçebilirsiniz.
5. Skaffold; Dockerfile'ı build eder, `k8s/*.yaml` manifestolarını uygular ve
   `portForward` sayesinde `localhost:8080` üzerinden API'ye erişebilirsiniz.

## Yerel Test (Cloud Code olmadan)

```bash
docker build -t otopark-otomasyon-backend .
docker run -p 8080:8080 -e TOTAL_CAPACITY=5 otopark-otomasyon-backend
curl -X POST localhost:8080/api/v1/park/giris \
  -H "Content-Type: application/json" \
  -d '{"plaka":"34ABC34","aracTipi":"OTOMOBIL"}'
```
