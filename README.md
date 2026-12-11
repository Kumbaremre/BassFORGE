# BassForge 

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

---

## Kod nerede?

- `PluginProcessor.cpp`: ses işleme (DSP). Saturasyon eğrileri `shape()` fonksiyonunda.
- `PluginEditor.cpp`: arayüz. Renkler `PluginEditor.h` içindeki `Theme` kısmında.

Yeni mod eklemek, renkleri değiştirmek ya da yeni knob koymak istersen söyle, beraber ekleriz.
