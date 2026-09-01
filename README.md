# Otopark Otomasyon Sistemi - Backend API 🅿️🚗

C++17 programlama dili kullanılarak geliştirilmiş, `cpp-httplib` ve `nlohmann/json` kütüphaneleriyle güçlendirilmiş hafif ve performanslı bir otopark yönetim arka uç (backend) API servisidir. Konteyner mimarilerine (Docker, Kubernetes / Minikube / GKE) uyumlu olacak şekilde tasarlanmıştır.

## 🌟 Özellikler

- **RESTful Endpoints:** Araç girişi, çıkışı, anlık doluluk durumu takibi ve sağlık kontrolü (`/health`) için uç noktalar.
- **Kapasite ve Çakışma Yönetimi:** Dinamik toplam kapasite kontrolü (`TOTAL_CAPACITY` çevre değişkeni desteği) ve içerideki araçların plaka bazlı mükerrer kontrolü.
- **Akıllı Ücretlendirme Motoru:** 
  - İlk 15 dakika **ücretsiz**.
  - Araç sınıfına göre (OTOMOBIL veya SUV) dakika hassasiyetli kademeli ücret hesaplama.
- **Eşzamanlılık (Thread-Safe):** Çoklu istekleri güvenle yönetmek için `std::mutex` ve `std::lock_guard` entegrasyonu.
- **Bulut ve DevOps Uyumlu:** Çevre değişkenleri (`PORT`, `TOTAL_CAPACITY`) ile dinamik konfigürasyon ve konteyner ortamlarına tam uyum.

## 🛠️ Kullanılan Teknolojiler

- **C++17:** Modern C++ standartları (akıllı işaretçiler, chronolar, algoritmalar).
- **cpp-httplib:** C++ için header-only HTTP/HTTPS sunucu kütüphanesi.
- **nlohmann/json:** Modern C++ projeleri için popüler JSON kütüphanesi.

## 🔌 API Uç Noktaları (Endpoints)

| İşlem | Metot | Uç Nokta (Endpoint) | Açıklama |
| :--- | :--- | :--- | :--- |
| **Sağlık Kontrolü** | `GET` | `/health` | Kubernetes liveness/readiness probe için servis durumu. |
| **Otopark Durumu** | `GET` | `/api/v1/park/durum` | Anlık kapasite, dolu/boş araç sayıları. |
| **Araç Girişi** | `POST` | `/api/v1/park/giris` | Plaka ve araç tipi (`OTOMOBIL` / `SUV`) ile giriş kaydı oluşturur. |
| **Araç Çıkışı** | `POST` | `/api/v1/park/cikis` | Plaka bilgisine göre geçen süreyi hesaplar, ücreti belirler ve kaydı sonlandırır. |

### Örnek İstek Gövdeleri (JSON)

- **Araç Giriş (`POST /api/v1/park/giris`):**
  ```json
  {
    "plaka": "34ABC123",
    "aracTipi": "OTOMOBIL"
  }
  ```

- **Araç Çıkış (`POST /api/v1/park/cikis`):**
  ```json
  {
    "plaka": "34ABC123"
  }
  ```

## ⚙️ Yapılandırma ve Çevre Değişkenleri

Uygulama, çalışma zamanında aşağıdaki çevre değişkenlerini (environment variables) destekler:
- `PORT`: Servisin çalışacağı port numarası (Varsayılan: `8080`).
- `TOTAL_CAPACITY`: Otoparkın toplam araç kapasitesi (Varsayılan: `50`).
