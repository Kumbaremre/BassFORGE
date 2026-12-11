# BassForge 🔥

808, synth bass ve reese'lere karakter katan, onları güçlendiren VST3 efekt plugin'i.
FL Studio, Ableton Live ve Reaper'da çalışır (Windows).

## Ne yapar?

Sesi ikiye böler:

- **Alt bant (sub):** Temiz ve mono kalır. Sistemde, kulüpte sağlam durur, faz sorunu çıkarmaz.
- **Üst harmonikler:** Sesin tamamı saturasyondan geçer, sadece crossover'ın üstündeki harmonikler
  geri eklenir. Böylece 808 telefon ya da laptop hoparlöründe bile duyulur, ama sub çamurlaşmaz.

Her şey 4x oversampling ile işlenir, bu yüzden distortion temiz ve aliasing'siz çıkar.

| Knob | Ne yapar |
|---|---|
| **CROSSOVER** | Sub ile üst bandı ayıran frekans (40–300 Hz). 808 için 90–130 Hz iyi bir başlangıç. |
| **SUB** | Temiz sub seviyesi (±12 dB). |
| **DRIVE** | Saturasyon miktarı. |
| **WARM / TAPE / GRIT / FOLD** | Saturasyon karakteri (aşağıda). |
| **HARMONICS** | Üretilen harmoniklerin ne kadar ekleneceği. |
| **TONE** | Harmoniklerin parlaklığı. Düşük = koyu ve dolgun, yüksek = cızırtılı ve öne çıkan. |
| **WIDTH** | Sadece üst bandın stereo genişliği (sub hep mono). Reese için 130–170% dene. |
| **OUTPUT** | Çıkış seviyesi. |
| **CLIP** | Çıkışta yumuşak clipper. -3 dB'ye kadar dokunmaz, sonrasını 0 dBFS altında tutar. |

**Modlar:**
- **WARM:** Yumuşak tanh. Dolgun, müzikal, her şeye uyar.
- **TAPE:** Asimetrik, çift harmonikler. Sıcak ve analog.
- **GRIT:** Sert clip. Agresif trap/drill 808'leri.
- **FOLD:** Wavefolder. Metalik, growl'lu. Reese ve dubstep basları için.

### Hızlı ayarlar
- **Trap 808:** GRIT, Drive 50%, Harmonics 70%, Tone 5 kHz, Crossover 110 Hz, CLIP açık
- **Temiz sub + biraz parlaklık:** WARM, Drive 30%, Harmonics 40%, Tone 3 kHz
- **Reese:** FOLD, Drive 45%, Harmonics 60%, Tone 8 kHz, Width 160%, Crossover 150 Hz

---

## Windows'ta derleme

### Yöntem A: Kendi bilgisayarında (Visual Studio ile)

1. **Visual Studio Community** indir ve kur: https://visualstudio.microsoft.com/
   Kurulumda **"Desktop development with C++"** seçeneğini işaretle (CMake de bununla gelir).
2. **Git** kur: https://git-scm.com/ (JUCE'u otomatik indirmek için gerekli).
3. Bu klasörü bir yere çıkart, örneğin `C:\dev\BassForge`.
4. Başlat menüsünden **"Developer PowerShell for VS"** aç ve şunları yaz:

   ```powershell
   cd C:\dev\BassForge
   cmake -B build
   cmake --build build --config Release
   ```

   İlk seferde JUCE indirildiği için 5–10 dakika sürebilir.
5. Hazır plugin şurada olur:
   `build\BassForge_artefacts\Release\VST3\BassForge.vst3`
6. `BassForge.vst3` klasörünü şuraya kopyala (yönetici izni ister):
   `C:\Program Files\Common Files\VST3\`
7. DAW'da plugin taraması yap:
   - **FL Studio:** Options → Manage plugins → Find plugins
   - **Ableton:** Settings → Plug-Ins → VST3 açık olsun → Rescan
   - **Reaper:** Preferences → Plug-ins → VST → Re-scan

### Yöntem B: Hiçbir şey kurmadan (GitHub Actions)

1. GitHub'da yeni bir repo aç ve bu klasördeki her şeyi yükle (`.github` klasörü dahil).
2. Repodaki **Actions** sekmesine gir. Derleme kendiliğinden başlar (yaklaşık 10 dakika).
3. Bitince çalışmanın sayfasındaki **Artifacts** kısmından `BassForge-VST3-Windows` dosyasını indir.
4. Zip'ten çıkan `BassForge.vst3` klasörünü yukarıdaki 6. adımdaki yere kopyala.

---

## Kod nerede?

- `PluginProcessor.cpp`: ses işleme (DSP). Saturasyon eğrileri `shape()` fonksiyonunda.
- `PluginEditor.cpp`: arayüz. Renkler `PluginEditor.h` içindeki `Theme` kısmında.

Yeni mod eklemek, renkleri değiştirmek ya da yeni knob koymak istersen söyle, beraber ekleriz.
