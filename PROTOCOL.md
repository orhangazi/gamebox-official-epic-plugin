# GameBOX mağaza eklentileri · API 1

İlk resmî paket `store-plugins/epic` dizinindedir. GameBOX, paket ile standart giriş ve çıkıştan UTF-8 JSON-RPC 2.0 kullanarak konuşur. Her istek ayrı bir süreçte çalışır. Satır sonu bir mesajı bitirir. İndirmelerde giriş kanalı kontrol bildirimleri için açık kalır. Eklenti gerektiğinde ilerleme bildirimleri gönderir ve aynı kimlikle tek bir sonuç veya hata döndürüp çıkar. Günlükler yalnızca stderr kanalına yazılabilir.

```json
{"jsonrpc":"2.0","id":1,"method":"install","params":{"gameId":"example","account":"example-account","installPath":"D:/Games","downloadId":"42","repair":false}}
{"jsonrpc":"2.0","method":"downloadProgress","params":{"downloadId":"42","status":"downloading","progress":25,"downloadedBytes":100,"totalBytes":400,"speedBytes":20}}
{"jsonrpc":"2.0","id":1,"result":{"account":"example-account","installed":{"example":{"path":"D:/Games/Example","bytes":500}}}}
```

## Sorumluluklar

- `manifest.json` mağaza kimliği, API sürümü, yetenekler, eşzamanlı indirme sınırı, çalıştırılacak dosya ve paketlenmiş bağımlılığı tanımlar.
- `initialize` yerel hesap, kurulumlar, giriş URL’si ve API sürümünü verir. `getAccount` ve `getInstalledGames` yerel durumu okur.
- `authenticate` geçici kodu stdin üzerinden alır. `logout` sadece eklentinin oturumunu kapatır. Oturum dosyaları ve indirme kontrol kayıtları `GAMEBOX_PLUGIN_DATA` altındadır. Epic için eski `accounts/epic` dizini korunur.
- `getLibrary` hesap ve oyunları döndürür. Her oyun için `app_id`, `name` ve varsa `external_uid` kullanılır. Eşleştirme ve veritabanı işlemleri GameBOX’a aittir.
- `getDownloadSize`, `launch` ve `uninstall` için oyun ve hesap kimlikleri gerekir. `install`, `verify` ve `resumeDownload` ayrıca hedef klasörü ve indirme kimliğini kullanır. Doğrulamaya devam ederken `repair` korunur.
- `pauseDownload` ve `cancelDownload` aynı kanala `params.downloadId` ile kimliksiz JSON-RPC bildirimi olarak gönderilir. Eklenti indirmeyi durdurur ve ilk isteği `stopped: true` ile yanıtlar. GameBOX kalan alt süreçleri Windows işlem grubuyla kapatır. Duraklatmada SQL kaydı korunur, iptalde kaldırılır. İkisi de oyun klasörünü silmez. `remainingBytes` kalan iş üzerinden hesaplanan ilerlemeyi belirtir.
- Yerel işlemler 3 saniyede yanıt vermelidir. Ağ ve indirme işlemleri arka planda çalışır. Başarılı sonuç için süreç normal şekilde 0 ile sonlanmalıdır.

## Paketleme

Bağımsız derleme için [README](README.md) dosyasına bakın. Eklenti doğrudan kurulum yetkisi vermez. GameBOX, derlemeye dahil edilmiş dosya özetlerini doğrular.
