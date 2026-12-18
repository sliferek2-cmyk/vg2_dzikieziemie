# Pogoda na odzieży i sierści

Próbka offline do [projektu wiatru i roślinności](../../docs/WIND_AND_VEGETATION.md). Kamera jedzie przed postacią R1 i proceduralnym wilkiem. Film trwa 24 s (1280 × 720, 24 kl./s). Kod nie zmienia działania Unreal Engine.

| Czas filmu | Co obserwować |
| --- | --- |
| 0–6 s | Mokra tkanina i sierść ciemnieją, pojawiają się odblaski. |
| 6–10 s | Kałuże zamarzają. Postać zwalnia po biegu. |
| 10–18 s | Śnieg zbiera się na barkach, szalu, włosach, głowie i grzbiecie wilka. |
| 18–24 s | Pokrywa zanika, odsłaniając wilgotne powierzchnie. |

## Odtworzenie

Wymagany Linux x86-64, Bash, GNU g++ z C++17, Python 3 z NumPy, SciPy i Pillow, fonty DejaVu Sans, FFmpeg z libx264 i ffprobe. Pracuj w tym katalogu. Zarezerwuj około 2 GB miejsca na pliki robocze.

Paczka ZIP zawiera walker.bin. Przy korzystaniu z samych źródeł potrzebna jest scena Dzikie-Ziemie-R1.blend z obiektem male i akcjami chodu oraz biegu. Eksport wykonaj w pustym katalogu roboczym z kopią tych źródeł. Eksporter zastępuje walker.bin. Próbki obejmują klatki 1–30 i 121–144. Test sprawdza topologię siatki.

```bash
# Tylko gdy brakuje walker.bin
blender -b /sciezka/Dzikie-Ziemie-R1.blend --python-exit-code 1 -P extract_actor.py
# Testy, render, dźwięk i weryfikacja liczby klatek
bash render.sh
```

Wynik to Dzikie-Ziemie-Pogoda-i-Siersc.mp4 i arkusz kontrolny finald.jpg. Kolejne uruchomienia nadpisują wyniki.

## Mechanika

- front.h i ahead.cpp określają przyspieszony przebieg pogody. Przy zmianach utrzymuj zgodność czasu i wiatru w obu przebiegach.
- duo.cpp symuluje pelerynę oraz końce szala na trzech łańcuchach sprężyn. Wilgotność zmniejsza wychylenie. Brakuje pełnych kolizji z ciałem.
- layers.inc wylicza przyciemnienie, połysk i pokrywę śniegu z ekspozycji, kierunku powierzchni oraz szumu w lokalnych współrzędnych. Oczy są wyłączone. Pokrywa wynika z krzywej czasu. Nie ma trwałego zapisu dla poszczególnych obiektów ani symulacji masy wody.
- wolf.inc tworzy uproszczonego wilka i animuje kłus. testduo.cpp sprawdza reakcję materiału, ochronę oczu i położenie modelu. render.sh sprawdza cały film.

W przyszłej integracji z UE warto przechowywać wilgotność i ilość śniegu osobno dla każdego obiektu, uwzględnić zadaszenie i ciepło ogniska oraz skalować szczegółowość materiału według odległości. Wydajność w grze wymaga osobnego pomiaru.
