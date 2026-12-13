# GameBOX · Epic Games

GameBOX API 1 için bağımsız Windows x64 mağaza eklentisi. Qt 6.8 ve C++17 kullanır. Ana GameBOX kaynak ağacı gerekmez.

## Derleme

PowerShell'de Visual Studio 2022 ve Qt 6.8 MSVC x64 ile çalıştırın.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64
cmake --build build --config Release
cpack --config build/CPackConfig.cmake -C Release -B build
```

CMake, Legendary 0.21.1 ile kaynak arşivini SHA-256 ile doğrular. Çevrimdışı derleme için bu iki dosyanın bulunduğu klasörü `-DLEGENDARY_DIR=...` ile seçin. ZIP, GameBOX tarafından sağlanan Qt Core çalışma ortamını kullanır. Çalıştırılabilir dosya, manifest ve Legendary dağıtımı aynı pakette yer alır.

## Kullanım

GameBOX, eklentiyi JSON-RPC üzerinden başlatır ve hesap dizinini `GAMEBOX_PLUGIN_DATA` ile verir. Bağımsız testlerde geçici dizin kullanın. Kimlik bilgilerini, oyunları veya indirme kayıtlarını bu depoya eklemeyin.

[Protokol](PROTOCOL.md) · [SDK](https://github.com/orhangazi/gamebox-plugin-sdk) · [Katalog](https://github.com/orhangazi/gamebox-plugin-registry)

Legendary için [bildirim](NOTICE.md) ve [lisans](LEGENDARY-LICENSE) dosyalarına bakın.
