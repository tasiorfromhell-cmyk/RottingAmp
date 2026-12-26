# RottingAmp 0.4.0

Wtyczka VST3 do nagrań DI gitary i basu. Każdy z trzech modeli odwzorowuje konkretną konfigurację z sesji, od przesteru Metal Muff przez czysty kanał wzmacniacza po kolumnę DL 212 z głośnikami G75 i mikrofony SM57.

| Model | Wzmacniacz | Mikrofony |
| --- | --- | --- |
| EVH 5150 | EVH 5150 Classic | Fredman, SM57 ON 0° oraz OFF 55° |
| Blackstar | Blackstar | Fredman, SM57 ON 0° oraz OFF 55° |
| Bass 5150 | EVH 5150 Classic, gitara basowa | Jeden SM57 na wprost, na styku kopułki i membrany |

## DI z sesji Blackstara na EVH 5150

1. Na ścieżce z czystym sygnałem **Blackstar GTR 2 DI** wybierz **EVH 5150**.
2. Naciśnij **SESSION**, aby wrócić do ustawień z sesji. Zostaw plik DI bez normalizacji, INPUT na 0 dB, GAIN na 5,0, CAB ON i oba suwaki SM57 na 0 dB.
3. Kliknij **BLACKSTAR DI MATCH** przy nazwie EVH 5150 CLASSIC. Czerwone **ON** oznacza aktywne dopasowanie. Przełączaj ON i OFF, żeby porównać oba brzmienia na tej samej partii.

Przełącznik jest domyślnie wyłączony. Dla oryginalnego DI z sesji 5150 zostaw **OFF**. Dopasowanie działa tylko w modelu EVH 5150, również z wyłączoną paczką. Po wybraniu Blackstara lub Bass 5150 przycisk znika. Po powrocie do EVH zachowuje ostatnie ustawienie. Przycisk SESSION wyłącza dopasowanie. Parametr **Blackstar DI Match** można automatyzować i zapisywać w projekcie.

### Kalibracja i wynik porównania

Sesje zawierają różne wykonania. Celem jest przeniesienie barwy i reakcji przesteru przy zachowaniu partii z wejścia. Profil nie zmienia wysokości nut ani rytmu. Do dokładnego porównania przebiegów byłoby potrzebne nagranie tego samego DI przepuszczonego przez fizyczny zestaw 5150 z sesji.

Na osobno wybranych aktywnych fragmentach obu DI z przedziału 8–56 s wyznaczono różnice widma. Filtr o minimalnej fazie połączono z pierwszym filtrem modelu EVH. Dodatkowa łagodna korekcja dołu i niskiego środka po przesterze, przed rozdzieleniem sygnału na mikrofony, uwzględnia zmierzony balans nagrania 5150. Przełączenie trwa 20 ms i nie dodaje latencji. Filtry mikrofonów i ich wzajemne przesunięcie czasowe pozostają takie same.

Poniższy test porównuje fragment 56–69 s DI Blackstara przetworzonego przez EVH 5150 z nagraniami mikrofonów z sesji 5150. Ustawienia domyślne, 44,1 kHz, bez wyrównania głośności. Podano średnią z bezwzględnych różnic poziomu w ośmiu pasmach od 80 Hz do 8 kHz. W każdym paśmie porównano średnią moc w oknach Hann po 8192 próbki z 50% nakładaniem. Granice w Hz wynoszą 80, 125, 250, 500, 1000, 2000, 4000, 6000 i 8000.

| Porównanie z mikrofonami 5150 | MATCH OFF | MATCH ON |
| --- | ---: | ---: |
| SM57 na wprost | 1,65 dB | 0,18 dB |
| SM57 pod kątem 55° | 1,69 dB | 0,17 dB |
| Suma obu mikrofonów | 1,65 dB | 0,16 dB |

Dla sumy z włączonym dopasowaniem największa różnica w jednym z ośmiu pasm to 0,61 dB (500–1000 Hz). Te pomiary opisują średnią barwę wybranego fragmentu. Poszczególne nuty, ataki i dynamika zależą od wykonania.

## Regulacja przesteru

Czerwone pokrętło **GAIN** działa na wszystkich trzech modelach, również przy **CAB OFF**. Zacznij od **5,0** (godz. 12). Przy wyłączonym DI Match to ustawienie zachowuje brzmienie wtyczki 0.2.0. Obrót w lewo zmniejsza nasycenie, a obrót w prawo je zwiększa. Dwuklik przywraca 5,0 bez zmiany innych ustawień.

- **INPUT** dopasowuje poziom DI na wejściu. Przy tych samych plikach z sesji zostaw 0 dB.
- **GAIN** w zakresie 0–10 zmienia wysterowanie trzech stopni przesteru. Zmiany są wygładzane przez 20 ms. Dla każdego modelu dobrano osobną, częściową kompensację poziomu. Pozycja 0 oznacza najmniejszy przester, nadal słychać cały tor.
- **OUTPUT** pozwala wyrównać głośność po ustawieniu przesteru.

Nagrania dokumentują jedno ustawienie sprzętu. Przebieg regulacji po obu stronach 5,0 jest przybliżeniem. Przy 5,0 uzyskano identyczne próbki jak w 0.2.0 na fragmentach DI z 57–63 s dla wszystkich trzech modeli, przy CAB ON i OFF, z częstotliwościami 44,1, 48 i 96 kHz.

## Przełącznik CAB i zewnętrzne impulsy IR

Przycisk **CAB** znajduje się obok **Session**. Działa na gitarach i basie. Możesz go automatyzować w DAW parametrem **Cabinet**. Przełączenie zajmuje ok. 15 ms. Stan zapisuje się z projektem i pozostaje taki sam po zmianie wzmacniacza.

- **CAB ON** jest domyślnie włączony. Słychać profil z sesji z kolumną DL 212 i mikrofonami SM57. Projekty z 0.1.0 otwierają się w tym trybie.
- **CAB OFF** omija końcowe filtry kolumny i mikrofonów. Suwaki znikają i zachowują swoje ustawienia. Nadal działają przester, Input, Output, LOW, MID, HI, PRESENCE i RESONANCE lub DEPTH.
- **Z własną paczką** ustaw łańcuch w REAPER-ze w kolejności **DI → RottingAmp (CAB OFF) → wtyczka do IR**. Wczytaj impuls kolumny, ustaw 100% wet i wyłącz domieszkę dry. Dopasuj głośność na wyjściu wtyczki do IR. Przed powrotem do CAB ON wyłącz zewnętrzny IR, aby uniknąć dwóch filtrów kolumny.

Nagrania zawierały DI i ścieżki mikrofonowe. Sygnał w CAB OFF pochodzi z trzeciego stopnia nieliniowego modelu, przed filtrem FIR. Usuwamy składową stałą filtrem 15 Hz i stosujemy stałą korektę poziomu dla każdego modelu. Jest to przybliżenie sygnału sprzed kolumny. Część liniowej charakterystyki wzmacniacza mogła zostać ujęta w pomijanym filtrze. Bez zewnętrznego IR można usłyszeć znacznie więcej góry.

## Aktualizacja z wersji 0.1.0–0.3.0

Zapisz projekt i zamknij DAW. Zastąp poprzedni folder `RottingAmp.vst3` nowym w tym samym katalogu. Kopię starej wersji trzymaj poza ścieżkami skanowanymi przez DAW. Po uruchomieniu REAPER-a wykonaj ponowne skanowanie VST. Po wybraniu modelu EVH 5150 zobaczysz przycisk **BLACKSTAR DI MATCH**.

Zachowano identyfikator VST3 i kolejność dotychczasowych parametrów automatyzacji. Starsze projekty otwierają się z dopasowaniem DI wyłączonym. Projekty z 0.3.0 zachowują GAIN. Projekty z 0.1.0 i 0.2.0 otrzymują GAIN 5,0. Wtyczka odczytuje stan CAB od 0.2.0, a dla 0.1.0 włącza kolumnę.

## Pierwsze uruchomienie w REAPER-ze

1. Skopiuj **cały folder** `RottingAmp.vst3` do katalogu skanowanego przez REAPER, na przykład `C:\Program Files\Common Files\VST3`. Zachowaj podfolder `Contents`.
2. Wybierz **Options → Preferences → Plug-ins → VST → Re-scan**. Możesz też wybrać własny katalog i dopisać go do ścieżek VST.
3. Na ścieżce z czystym sygnałem DI wybierz **FX → VST3 → RottingAmp (Rotting Audio)**. Przy grze na żywo włącz monitoring wejścia w DAW.
4. Wybierz model i naciśnij **Session**. Ustaw poziom pliku DI na 0 dB. Zacznij bez dodatkowego przesteru, symulacji kolumny, korektora ani normalizacji. Te brzmienia uwzględniają cały zarejestrowany tor.
5. Przy innym instrumencie dopasuj **Input** do reakcji na kostkę. **Output** służy do zmiany głośności bez zmiany przesteru. Przy czerwonym wskaźniku OUT zmniejsz poziom.

## Obsługa

- **Session** wyłącza DI Match, włącza CAB ON, przywraca ustawienie wszystkich gałek na godz. 12 i poziom mikrofonów 0 dB, zachowując wybrany model. Dwuklik przywraca pojedynczy regulator.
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

Domyślnie panel wyświetla prosty emblemat. Aby osadzić własny baner PNG z logo na środku (proporcje 16∶9), dodaj do konfiguracji CMake `-DROT_BANNER="D:/sciezka/Studio.png"`. Gotowa wtyczka nie potrzebuje zewnętrznego pliku graficznego. Grafika studia pozostaje poza repozytorium.

Opcja `-DROT_HOST=ON` dodaje osobny program testowy. Załaduj gotowy VST3 i podaj mono 32-bit float little-endian bez nagłówka. Po ścieżkach podaj indeks modelu (0, 1 lub 2), częstotliwość próbkowania i bufor. Opcjonalnie dopisz kolejno stan CAB (0 lub 1), GAIN (0–10) oraz DI Match (0 lub 1).

```powershell
cmake -S . -B build -DROT_HOST=ON
cmake --build build --config Release --target check_vst3
build/check_vst3_artefacts/Release/check_vst3.exe build/RottingAmp_artefacts/Release/VST3/RottingAmp.vst3 input.f32 output.f32 0 44100 128 1 5 1
```

Żeby sprawdzić odczyt stanu starszej wersji, uruchom `check_vst3.exe --upgrade <stary-pakiet.vst3> <nowy-pakiet.vst3>`. Program zapisze ustawienia w 0.1.0, 0.2.0 lub 0.3.0, załaduje je w 0.4.0 i sprawdzi także zapis i odczyt CAB OFF, GAIN i DI Match.

## Ponowne dopasowanie modeli

Ten krok jest opcjonalny. Wtyczka zawiera już gotowe profile. Skrypty do kalibracji działają lokalnie z Pythonem 3.12 i NumPy 2.3.5. Oczekują zsynchronizowanych plików WAV PCM mono 16 bitów, 44,1 kHz o długości co najmniej 67 sekund. Nazwy plików są w tabeli `names` w `tools/train.py`. Przy nowych nagraniach dostosuj nazwy i przedziały czasowe. Eksport do pliku testowego pozwala sprawdzić wynik przed podmianą `src/Profiles.h` i ponowną kompilacją.

```powershell
$audio = "D:/Stems"
0..2 | ForEach-Object { python tools/train.py $audio build/measurements $_ 3600 }
python tools/export.py $audio build/measurements build/Profiles.h
python tools/di_match.py $audio build/measurements/triple0.npz build/DiMatch.h
python tools/validate.py $audio build/Release/check_signal.exe
python tools/validate_match.py $audio build/check_vst3_artefacts/Release/check_vst3.exe build/RottingAmp_artefacts/Release/VST3/RottingAmp.vst3
```

Skrypt `di_match.py` generuje alternatywny pierwszy filtr EVH w pliku `DiMatch.h`. Pięć pasm korekcji po przesterze w `matchBands` w pliku `src/Engine.cpp` dobrano dla tej sesji. Przy zmianie materiału źródłowego warto sprawdzić je ponownie. Walidatory mierzą aktualnie zbudowane wersje programu `check_signal` i wtyczki VST3. Po wymianie nagłówków w katalogu `src` zbuduj je ponownie. Materiał audio i robocze pliki pomiarowe pozostają poza Git.

## Zależności

Projekt korzysta z [JUCE 8.0.6](https://github.com/juce-framework/JUCE/tree/8.0.6) oraz dołączonego do tej wersji [VST3 SDK](https://github.com/juce-framework/JUCE/blob/8.0.6/modules/juce_audio_processors/format_types/VST3_SDK/LICENSE.txt). [Informacje licencyjne JUCE i jego zależności](https://github.com/juce-framework/JUCE/blob/8.0.6/LICENSE.md). Nazwy urządzeń identyfikują sprzęt użyty podczas sesji. RottingAmp jest niezależnym projektem.
