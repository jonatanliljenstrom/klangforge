# KlangForge MultiFX — macOS VST3 & Audio Unit (Ableton Live)

Skapad med KlangForge. Innehåller komplett C++20 / JUCE 8-källkod som bygger en Universal Binary (`arm64` för Apple Silicon + `x86_64` för Intel) för både **VST3** och **Audio Unit (AU)**.

### Delay i Ableton

Välj **Free** för millisekunder eller **1/16**, **1/8**, **1/8.** (punkterad åttondel) eller **1/4** för att följa projektets tempo. Tiden gäller vänster kanal och mono. Höger kanal använder som tidigare 75 % av tiden. Maximal tid är två sekunder. Om värdprogrammet saknar tempo används Time ms.

---

## Alternativ A: Bygg i molnet gratis med GitHub Actions (inget Xcode krävs lokalt)

1. Skapa ett nytt (privat eller publikt) repository på GitHub och ladda upp alla filer i denna mapp (inklusive den dolda mappen `.github/`).
2. Öppna fliken **Actions** i ditt GitHub-repository och kör **Build macOS VST3 and AU**.
3. När bygget är klart (~3 min) laddar du ner artefakten **KlangForgeMultiFX-macOS-VST3-AU**.
4. Packa upp och kopiera filerna till dina macOS plugin-mappar:
   - `*.vst3` → `~/Library/Audio/Plug-Ins/VST3/`
   - `*.component` → `~/Library/Audio/Plug-Ins/Components/`
5. Om macOS varnar för okänd utvecklare vid första öppning, kör i Terminal:
   ```bash
   xattr -cr ~/Library/Audio/Plug-Ins/VST3/"KlangForge MultiFX.vst3"
   xattr -cr ~/Library/Audio/Plug-Ins/Components/"KlangForge MultiFX.component"
   ```

---

## Alternativ B: Bygg lokalt på din Mac

Krav: Xcode Command Line Tools (`xcode-select --install`) och CMake (`brew install cmake`).

Kör i Terminal i denna mapp:

```bash
chmod +x build_macos.sh
./build_macos.sh
```

Skriptet hämtar JUCE 8 automatiskt, kompilerar Universal Binary för Apple Silicon & Intel, ad-hoc-signerar pluginet och kopierar `.vst3` och `.component` direkt till dina Ableton Live-mappar.

---

## Aktivera i Ableton Live

1. Öppna Ableton Live → **Settings** (Cmd + ,) → **Plug-Ins**.
2. Kontrollera att **Use VST3 Plug-In System Folders** och/eller **Use Audio Units** är **On**.
3. Klicka **Rescan**.
4. Leta upp **KlangForge MultiFX** under **Plug-Ins → VST3 / Audio Units → KlangForge Audio** och dra in på valfritt Audio- eller MIDI-spår.
