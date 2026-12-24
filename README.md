# RottingAmp 0.2.0

Wtyczka VST3 do nagrań DI gitary i basu. Każdy z trzech modeli odwzorowuje konkretną konfigurację z sesji, od przesteru Metal Muff przez czysty kanał wzmacniacza po kolumnę DL 212 z głośnikami G75 i mikrofony SM57.

| Model | Wzmacniacz | Mikrofony |
| --- | --- | --- |
| EVH 5150 | EVH 5150 Classic | Fredman, SM57 ON 0° oraz OFF 55° |
| Blackstar | Blackstar | Fredman, SM57 ON 0° oraz OFF 55° |
| Bass 5150 | EVH 5150 Classic, gitara basowa | Jeden SM57 na wprost, na styku kopułki i membrany |

## Przełącznik CAB i zewnętrzne impulsy IR

Przycisk **CAB** znajduje się obok **Session**. Działa na gitarach i basie. Możesz go automatyzować w DAW parametrem **Cabinet**. Przełączenie zajmuje ok. 15 ms. Stan zapisuje się z projektem i pozostaje taki sam po zmianie wzmacniacza.

- **CAB ON** jest domyślnie włączony. Słychać profil z sesji z kolumną DL 212 i mikrofonami SM57. Projekty z 0.1.0 otwierają się w tym trybie.
- **CAB OFF** omija końcowe filtry kolumny i mikrofonów. Suwaki znikają i zachowują swoje ustawienia. Nadal działają przester, Input, Output, LOW, MID, HI, PRESENCE i RESONANCE lub DEPTH.
- **Z własną paczką** ustaw łańcuch w REAPER-ze w kolejności **DI → RottingAmp (CAB OFF) → wtyczka do IR**. Wczytaj impuls kolumny, ustaw 100% wet i wyłącz domieszkę dry. Dopasuj głośność na wyjściu wtyczki do IR. Przed powrotem do CAB ON wyłącz zewnętrzny IR, aby uniknąć dwóch filtrów kolumny.

Nagrania zawierały DI i ścieżki mikrofonowe. Sygnał w CAB OFF pochodzi z trzeciego stopnia nieliniowego modelu, przed filtrem FIR. Usuwamy składową stałą filtrem 15 Hz i stosujemy stałą korektę poziomu dla każdego modelu. Jest to przybliżenie sygnału sprzed kolumny. Część liniowej charakterystyki wzmacniacza mogła zostać ujęta w pomijanym filtrze. Bez zewnętrznego IR można usłyszeć znacznie więcej góry.

## Aktualizacja z 0.1.0

Zapisz projekt i zamknij DAW. Zastąp poprzedni folder `RottingAmp.vst3` nowym w tym samym katalogu. Kopię starej wersji trzymaj poza ścieżkami skanowanymi przez DAW. Obie wersje mają ten sam identyfikator VST3. Po uruchomieniu REAPER-a wykonaj ponowne skanowanie VST. Widoczny przycisk **CAB ON** potwierdza wczytanie nowej wersji.

## Pierwsze uruchomienie w REAPER-ze

1. Skopiuj **cały folder** `RottingAmp.vst3` do katalogu skanowanego przez REAPER, na przykład `C:\Program Files\Common Files\VST3`. Zachowaj podfolder `Contents`.
2. Wybierz **Options → Preferences → Plug-ins → VST → Re-scan**. Możesz też wybrać własny katalog i dopisać go do ścieżek VST.
3. Na ścieżce z czystym sygnałem DI wybierz **FX → VST3 → RottingAmp (Rotting Audio)**. Przy grze na żywo włącz monitoring wejścia w DAW.
4. Wybierz model i naciśnij **Session**. Ustaw poziom pliku DI na 0 dB. Zacznij bez dodatkowego przesteru, symulacji kolumny, korektora ani normalizacji. Te brzmienia uwzględniają cały zarejestrowany tor.
5. Przy innym instrumencie dopasuj **Input** do reakcji na kostkę. **Output** służy do zmiany głośności bez zmiany przesteru. Przy czerwonym wskaźniku OUT zmniejsz poziom.

## Obsługa

- **Session** włącza CAB ON, przywraca ustawienie wszystkich gałek na godz. 12 i poziom mikrofonów 0 dB, zachowując wybrany model. Dwuklik przywraca pojedynczy regulator.
- **ON** to mikrofon na wprost, **OFF** to mikrofon pod kątem. Ustawienie 0 dB na obu suwakach sumuje obie ścieżki z ich oryginalną różnicą poziomu i czasu. Do odsłuchu jednego z nich opuść drugi do **MUTE**. Przy basie suwak OFF jest nieaktywny.
- **LOW**, **MID**, **HI** regulują odpowiednio dolną półkę przy 180 Hz, środek przy 720 Hz oraz górną półkę przy 2,35 kHz. Zakres każdego regulatora wynosi ±12 dB.
- **PRESENCE** reguluje górę przy 4,6 kHz. **RESONANCE** (w Blackstarze **DEPTH**) reguluje dół przy 105 Hz. Zakres wynosi ±9 dB.
- Pokrętła korygują zmierzony profil. W położeniu środkowym korekcja jest neutralna. Charakterystyki regulacji poza tym położeniem są projektowe, ponieważ materiał źródłowy obejmował jedno ustawienie sprzętu.
- Parametry są automatyzowalne i zapisują się w projekcie. Kanały stereo są niezależne. Zmiana wzmacniacza trwa 30 ms, aby ograniczyć trzaski. Poziomy i korekcja pozostają wspólne przy przełączaniu modeli.

## Metoda i miary zgodności dla CAB ON

Każdy profil powstał z pary DI i odpowiadających mu ścieżek z mikrofonów. Trzy kaskadowe filtry FIR po 512 próbek z asymetrycznymi nieliniowościami modelują zależny od poziomu przester. Dla każdej pozycji mikrofonu wyznaczono oddzielny filtr FIR o długości 2048 próbek na podstawie widma wzajemnego i mocy sygnałów. Odpowiedzi zawierają także charakter wzmacniacza i kolumny. Do działania wystarczają współczynniki wbudowane w VST3. Repozytorium nie zawiera nagrań.

Do dopasowania użyto dźwięku sprzed 56. sekundy. Poniżej porównanie fragmentu 59–67 s tych samych wykonań, przy neutralnym EQ i bez wyrównywania głośności. Różnica RMS oznacza poziom modelu względem referencji. Dla gitar referencją jest suma ścieżek ON i OFF, każda na 0 dB.

| Wyjście wtyczki | Różnica RMS | Korelacja próbek |
| --- | ---: | ---: |
| EVH 5150, ON + OFF | −0,09 dB | 0,918 |
| Blackstar, ON + OFF | +0,17 dB | 0,929 |
| Bass 5150, ON | −0,12 dB | 0,979 |

Dla pięciu pojedynczych sygnałów mikrofonowych maksymalna różnica energii w badanych pasmach wynosiła około 0,44 dB. Granice pasm w Hz to 80, 125, 250, 500, 1000, 2000, 4000, 6000 i 8000. Wyniki opisują ten fragment. Inny przetwornik, poziom DI, sposób gry lub strojenie mogą zmienić rezultat. Szumu pomieszczenia, sprzężeń i przesłuchów obecnych wyłącznie na mikrofonach nie da się wiarygodnie przewidzieć z DI.

Silnik pracuje przy 44,1 kHz. W innych częstotliwościach używa konwersji z filtrem sinc i zgłasza dodatkowe opóźnienie do DAW. Dla 44,1 kHz jest to 0 próbek, dla 48 kHz 36 próbek, a dla 96 kHz 70 próbek. Naturalne opóźnienia toru mikrofonowego pozostają w profilach.

## Budowanie

Wymagane są CMake od wersji 3.22, kompilator C++17 oraz JUCE 8.0.6. Na Windows użyj Visual Studio z narzędziami C++ i Windows SDK. CMake pobiera JUCE z oficjalnego repozytorium. Do pracy offline dodaj przy konfiguracji opcję `-DJUCE_SOURCE="C:/sciezka/JUCE"`.

```powershell
cmake -S . -B build -A x64 -DROT_TESTS=ON
cmake --build build --config Release --target RottingAmp_VST3 check_signal check_amp
ctest --test-dir build -C Release --output-on-failure
```

Wynik znajduje się w `build/RottingAmp_artefacts/Release/VST3/RottingAmp.vst3`. Test `check_signal` sprawdza tor DSP, niezależność kanałów i sumowanie mikrofonów przy różnych buforach i częstotliwościach. `check_amp` sprawdza panel, parametry, stan i automatyzację.

Opcja `-DROT_HOST=ON` dodaje osobny program testowy. Załaduj gotowy VST3 i podaj mono 32-bit float little-endian bez nagłówka. Po ścieżkach podaj indeks modelu (0, 1 lub 2), częstotliwość próbkowania i bufor. Opcjonalny argument na końcu wymusza stan CAB (0 wyłącza, 1 włącza).

```powershell
cmake -S . -B build -DROT_HOST=ON
cmake --build build --config Release --target check_vst3
build/check_vst3_artefacts/Release/check_vst3.exe build/RottingAmp_artefacts/Release/VST3/RottingAmp.vst3 input.f32 output.f32 0 44100 128
```

Żeby sprawdzić odczyt stanu starszej wersji, uruchom `check_vst3.exe --upgrade <stary-pakiet.vst3> <nowy-pakiet.vst3>`. Program zapisze ustawienia w 0.1.0, załaduje je w 0.2.0 i sprawdzi także zapis i odczyt CAB OFF.

## Ponowne dopasowanie modeli

Ten krok jest opcjonalny. Wtyczka zawiera już gotowe profile. Skrypty do kalibracji działają lokalnie z Pythonem 3.12 i NumPy 2.3.5. Oczekują zsynchronizowanych plików WAV PCM mono 16 bitów, 44,1 kHz o długości co najmniej 67 sekund. Nazwy plików są w tabeli `names` w `tools/train.py`. Przy nowych nagraniach dostosuj nazwy i przedziały czasowe. Eksport do pliku testowego pozwala sprawdzić wynik przed podmianą `src/Profiles.h` i ponowną kompilacją.

```powershell
$audio = "D:/Stems"
0..2 | ForEach-Object { python tools/train.py $audio build/measurements $_ 3600 }
python tools/export.py $audio build/measurements build/Profiles.h
python tools/validate.py $audio build/Release/check_signal.exe
```

Walidator mierzy modele zaszyte w aktualnie zbudowanym programie `check_signal`. Materiał audio i robocze pliki pomiarowe pozostają poza Git.

## Zależności

Projekt korzysta z [JUCE 8.0.6](https://github.com/juce-framework/JUCE/tree/8.0.6) oraz dołączonego do tej wersji [VST3 SDK](https://github.com/juce-framework/JUCE/blob/8.0.6/modules/juce_audio_processors/format_types/VST3_SDK/LICENSE.txt). [Informacje licencyjne JUCE i jego zależności](https://github.com/juce-framework/JUCE/blob/8.0.6/LICENSE.md). Nazwy urządzeń identyfikują sprzęt użyty podczas sesji. RottingAmp jest niezależnym projektem.
