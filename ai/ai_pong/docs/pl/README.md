# AI Pong

[English](../../README.md) · **Polski**

Paletka na dole ekranu uczy się grać w Ponga sama, bez ani jednej linijki kodu mówiącej jej _jak_ grać.
Aplikacja pokazuje dwie zupełnie różne metody uczenia, które można przełączać w locie i porównać:

- **Q-learning** (uczenie ze wzmocnieniem, ang. _reinforcement learning_): jeden agent gra tysiące piłek i zapisuje w tabeli,
  który ruch w jakiej sytuacji się opłacał.
- **Neuroewolucja** (algorytm genetyczny + sieć neuronowa): 25 małych sieci neuronowych gra jednocześnie, najlepsze
  "przeżywają" i mają lekko zmienione potomstwo.

Gdy agent się nauczy, w trybie **Play vs AI** można z nim zagrać: Ty sterujesz pomarańczową paletką na górze.

## Od czego zacząć czytanie

Objaśnienia są pisane dla kogoś, kto nigdy nie miał do czynienia ze sztuczną inteligencją. Czytaj po kolei:

1. [Podstawy: agent, środowisko, nagroda](1-podstawy.md): czym w ogóle jest "uczenie się" programu i dlaczego Pong.
2. [Q-learning krok po kroku](2-q-learning.md): tabela Q, równanie Bellmana na liczbach, eksploracja.
3. [Neuroewolucja krok po kroku](3-neuroewolucja.md): neuron, sieć, genom, selekcja i mutacja.
4. [Porównanie, eksperymenty i słowniczek](4-porownanie-i-eksperymenty.md): co z czym porównać, co pozmieniać w
   kodzie, żeby zobaczyć, jak to działa, i dokąd iść dalej.

## Sterowanie

| Co                      | Klawiatura            | Mysz / dotyk                               |
| ----------------------- | --------------------- | ------------------------------------------ |
| Zmień metodę uczenia    | `Tab`                 | przyciski _Q-learning_ / _Neuroevolution_  |
| Prędkość treningu       | `1` `2` `3` `4`       | przyciski _1x_ / _10x_ / _100x_ / _max_    |
| Trening / gra z agentem | `P`                   | przyciski _Train_ / _Play vs AI_           |
| Pauza                   | `Spacja`              | przycisk _Pause_                           |
| Zacznij naukę od zera   | `R`                   | przycisk _Reset learning_                  |
| Twoja paletka (gra)     | `←` `→` lub `A` `D`   | najedź myszą na pole albo przeciągnij palcem |
| Wyjście (wersja natywna)| `Esc`                 |                                            |

Prędkość _1x_ to czas rzeczywisty (120 kroków symulacji na sekundę). _max_ liczy tyle, ile zdąży w ~10 ms każdej klatki:
Q-learning dochodzi wtedy do 30-45 odbić na piłkę w kilka sekund. Żeby _zobaczyć_ naukę, ustaw _100x_.

## Jak zbudować i uruchomić

Tak jak resztę repozytorium (patrz główny [README](../../../../README.md)), target nazywa się `ai_pong`:

```bash
cmake --preset ninja && cmake --build --preset ninja --target ai_pong
cmake --preset emscripten && cmake --build --preset emscripten --target ai_pong   # wersja WebAssembly
```

Testy (tylko build natywny): `ai_learning_tests` sprawdzają m.in., że obie metody rzeczywiście uczą się odbijać piłkę.

## Mapa kodu

Ścieżki w tej dokumentacji są podane względem katalogu `ai/ai_pong`.

| Plik                                   | Co robi                                                                         |
| -------------------------------------- | ------------------------------------------------------------------------------- |
| `core/pong_env.*`                      | Sama gra, bez grafiki: "środowisko". Stały krok czasu 1/120 s.                  |
| `core/trainer.*`                       | Wspólny interfejs obu metod uczenia (trenuj, zagraj, statystyki, wykres).       |
| `core/q_learning_trainer.*`            | Q-learning: zamiana gry na stan, nagrody, pętla uczenia.                        |
| `core/evolution_trainer.*`             | Neuroewolucja: populacja sieci, ocena, kolejne pokolenia.                       |
| `../ai_common/q_table.*`               | Ogólna tabela Q i wzór aktualizacji, niezwiązane z Pongiem.                     |
| `../ai_common/neural_network.*`        | Mała sieć neuronowa (warstwy, tanh) z dostępem do wag jako "genomu".            |
| `../ai_common/evolution.*`             | Jeden krok algorytmu genetycznego: selekcja, elitaryzm, mutacja.                |
| `pong_scene.*`, `text_cache.*`         | Okno, rysowanie, przyciski, wykres, sterowanie.                                 |
| `../_tests_/learning_tests/`           | Testy jednostkowe.                                                              |

Logika uczenia (`core/`, `ai_common/`) nie wie nic o oknie ani o rysowaniu. Dzięki temu da się ją testować i uruchamiać
dowolnie szybko, a grafika tylko co klatkę "zagląda", co się dzieje.
