// Otopark Otomasyon Sistemi - Backend API
// C++17, cpp-httplib + nlohmann/json kullanılarak yazılmıştır.

#include <httplib.h>
#include <nlohmann/json.hpp>
#include <chrono>
#include <mutex>
#include <unordered_map>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <ctime>

using json = nlohmann::json;

// ---------------------------------------------------------------------------
// Araç Tipi Tanımı
// ---------------------------------------------------------------------------
enum class AracTipi { OTOMOBIL, SUV };

std::string aracTipiToString(AracTipi t) {
    return t == AracTipi::OTOMOBIL ? "OTOMOBIL" : "SUV";
}

bool stringToAracTipi(const std::string& s, AracTipi& out) {
    if (s == "OTOMOBIL") { out = AracTipi::OTOMOBIL; return true; }
    if (s == "SUV")      { out = AracTipi::SUV;      return true; }
    return false;
}

// ---------------------------------------------------------------------------
// Park Kaydı
// ---------------------------------------------------------------------------
struct ParkKaydi {
    AracTipi aracTipi;
    std::chrono::system_clock::time_point girisZamani;
};

// ---------------------------------------------------------------------------
// Otopark Yönetici Sınıfı: kapasite kontrolü + giriş/çıkış + ücretlendirme
// ---------------------------------------------------------------------------
class OtoparkYonetici {
public:
    explicit OtoparkYonetici(int kapasite) : toplamKapasite(kapasite) {}

    enum class GirisSonuc { BASARILI, KAPASITE_DOLU, ZATEN_ICERIDE };
    enum class CikisSonuc { BASARILI, BULUNAMADI };

    GirisSonuc giris(const std::string& plaka, AracTipi tip,
                      std::chrono::system_clock::time_point& zamanOut) {
        std::lock_guard<std::mutex> lock(mtx);
        if (kayitlar.find(plaka) != kayitlar.end()) {
            return GirisSonuc::ZATEN_ICERIDE;
        }
        // KONTROL MEKANİZMASI: kapasite doluysa girişe izin verme
        if (static_cast<int>(kayitlar.size()) >= toplamKapasite) {
            return GirisSonuc::KAPASITE_DOLU;
        }
        auto now = std::chrono::system_clock::now();
        kayitlar[plaka] = ParkKaydi{tip, now};
        zamanOut = now;
        return GirisSonuc::BASARILI;
    }

    CikisSonuc cikis(const std::string& plaka, double& ucretOut,
                       long& dakikaOut, AracTipi& tipOut) {
        std::lock_guard<std::mutex> lock(mtx);
        auto it = kayitlar.find(plaka);
        if (it == kayitlar.end()) {
            return CikisSonuc::BULUNAMADI;
        }
        auto now = std::chrono::system_clock::now();
        auto gecenDk = std::chrono::duration_cast<std::chrono::minutes>(
                           now - it->second.girisZamani)
                           .count();
        tipOut = it->second.aracTipi;
        dakikaOut = gecenDk;
        ucretOut = ucretHesapla(tipOut, gecenDk);
        kayitlar.erase(it);
        return CikisSonuc::BASARILI;
    }

    json durum() {
        std::lock_guard<std::mutex> lock(mtx);
        json j;
        int dolu = static_cast<int>(kayitlar.size());
        j["toplamKapasite"] = toplamKapasite;
        j["doluSayisi"] = dolu;
        j["bosSayisi"] = toplamKapasite - dolu;
        j["durum"] = (dolu >= toplamKapasite) ? "DOLU" : "MUSAIT";
        return j;
    }

    // Ücret Hesaplama Kuralı: ilk 15 dk ücretsiz, sonrası araç tipine göre
    // dakika bazlı (saatlik tarifenin dakikaya bölünmesiyle) hesaplanır.
    static double ucretHesapla(AracTipi tip, long dakika) {
        constexpr long UCRETSIZ_DK = 15;
        if (dakika <= UCRETSIZ_DK) return 0.0;

        long ucretliDk = dakika - UCRETSIZ_DK;
        double saatlikUcret = (tip == AracTipi::OTOMOBIL) ? 15.0 : 25.0; // TL/saat
        double dakikaUcreti = saatlikUcret / 60.0;
        double ucret = ucretliDk * dakikaUcreti;
        return std::round(ucret * 100.0) / 100.0; // 2 ondalık basamak
    }

private:
    int toplamKapasite;
    std::mutex mtx;
    std::unordered_map<std::string, ParkKaydi> kayitlar;
};

// ---------------------------------------------------------------------------
// main
// ---------------------------------------------------------------------------
int main() {
    int kapasite = 50;
    if (const char* env = std::getenv("TOTAL_CAPACITY")) {
        try { kapasite = std::stoi(env); } catch (...) {}
    }
    int port = 8080;
    if (const char* envPort = std::getenv("PORT")) {
        try { port = std::stoi(envPort); } catch (...) {}
    }

    OtoparkYonetici yonetici(kapasite);
    httplib::Server svc;

    // Kubernetes liveness/readiness probe uç noktası
    svc.Get("/health", [](const httplib::Request&, httplib::Response& res) {
        res.set_content(R"({"durum":"saglikli"})", "application/json");
    });

    // Anlık kapasite/durum bilgisi
    svc.Get("/api/v1/park/durum", [&](const httplib::Request&, httplib::Response& res) {
        res.set_content(yonetici.durum().dump(), "application/json");
    });

    // Araç Girişi
    svc.Post("/api/v1/park/giris", [&](const httplib::Request& req, httplib::Response& res) {
        json body;
        try {
            body = json::parse(req.body);
        } catch (...) {
            res.status = 400;
            res.set_content(R"({"hata":"Gecersiz JSON gövdesi"})", "application/json");
            return;
        }
        if (!body.contains("plaka") || !body.contains("aracTipi")) {
            res.status = 400;
            res.set_content(R"({"hata":"plaka ve aracTipi alanlari zorunludur"})", "application/json");
            return;
        }

        std::string plaka = body["plaka"].get<std::string>();
        std::string tipStr = body["aracTipi"].get<std::string>();
        AracTipi tip;
        if (!stringToAracTipi(tipStr, tip)) {
            res.status = 400;
            res.set_content(R"({"hata":"aracTipi 'OTOMOBIL' veya 'SUV' olmalidir"})", "application/json");
            return;
        }

        std::chrono::system_clock::time_point zaman;
        auto sonuc = yonetici.giris(plaka, tip, zaman);

        if (sonuc == OtoparkYonetici::GirisSonuc::KAPASITE_DOLU) {
            res.status = 409; // Conflict
            res.set_content(R"({"hata":"Otopark dolu, arac girisine izin verilmiyor"})", "application/json");
            return;
        }
        if (sonuc == OtoparkYonetici::GirisSonuc::ZATEN_ICERIDE) {
            res.status = 409;
            res.set_content(R"({"hata":"Bu plakaya ait arac zaten otoparkta"})", "application/json");
            return;
        }

        auto zamanEpoch = std::chrono::system_clock::to_time_t(zaman);
        json resp;
        resp["mesaj"] = "Giris basarili";
        resp["plaka"] = plaka;
        resp["aracTipi"] = aracTipiToString(tip);
        resp["girisZamaniEpoch"] = static_cast<long>(zamanEpoch);
        res.status = 201;
        res.set_content(resp.dump(), "application/json");
    });

    // Araç Çıkışı ve Ücret Hesaplama
    svc.Post("/api/v1/park/cikis", [&](const httplib::Request& req, httplib::Response& res) {
        json body;
        try {
            body = json::parse(req.body);
        } catch (...) {
            res.status = 400;
            res.set_content(R"({"hata":"Gecersiz JSON gövdesi"})", "application/json");
            return;
        }
        if (!body.contains("plaka")) {
            res.status = 400;
            res.set_content(R"({"hata":"plaka alani zorunludur"})", "application/json");
            return;
        }

        std::string plaka = body["plaka"].get<std::string>();
        double ucret = 0.0;
        long dakika = 0;
        AracTipi tip;
        auto sonuc = yonetici.cikis(plaka, ucret, dakika, tip);

        if (sonuc == OtoparkYonetici::CikisSonuc::BULUNAMADI) {
            res.status = 404;
            res.set_content(R"({"hata":"Bu plakaya ait aktif kayit bulunamadi"})", "application/json");
            return;
        }

        json resp;
        resp["mesaj"] = "Cikis basarili";
        resp["plaka"] = plaka;
        resp["aracTipi"] = aracTipiToString(tip);
        resp["gecenSureDakika"] = dakika;
        resp["ucret"] = ucret;
        res.set_content(resp.dump(), "application/json");
    });

    std::cout << "Otopark Otomasyon API " << port
              << " portunda calisiyor. Toplam Kapasite=" << kapasite << std::endl;
    svc.listen("0.0.0.0", port);
    return 0;
}
