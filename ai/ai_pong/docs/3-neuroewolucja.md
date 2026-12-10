# 3. Neuroewolucja krok po kroku

[← Q-learning](2-q-learning.md) · [README](../README.md) · [Dalej: porównanie i eksperymenty →](4-porownanie-i-eksperymenty.md)

Kod: `core/evolution_trainer.cpp` (Pong), `../ai_common/neural_network.cpp` (sieć) i `../ai_common/evolution.cpp`
(algorytm genetyczny).

## Idea w jednym zdaniu

Zamiast uczyć jednego gracza, robimy **25 losowych graczy**, każemy im zagrać, **najlepszych zostawiamy**, a resztę
zastępujemy ich **lekko zmienionymi kopiami**. I tak w kółko, pokolenie po pokoleniu, jak w ewolucji biologicznej.

"Gracz" to tutaj mała **sieć neuronowa**, a "zmiana" to drobna zmiana liczb w jej wnętrzu.

## Część 1: sieć neuronowa bez tajemnic

### Pojedynczy neuron

Neuron to bardzo prosta funkcja. Dostaje kilka liczb, każdą mnoży przez jej **wagę**, dodaje wszystko razem z liczbą
zwaną **biasem** (przesunięciem) i przepuszcza wynik przez **funkcję aktywacji**:

```
wyjście = aktywacja(w1·x1 + w2·x2 + ... + wn·xn + b)
```

Przykład: neuron z dwoma wejściami, wagi w1 = 2, w2 = -1, bias b = 0,5. Dla wejść x1 = 0,3 i x2 = 0,8:

```
suma = 2·0,3 + (−1)·0,8 + 0,5 = 0,6 − 0,8 + 0,5 = 0,3
wyjście = tanh(0,3) ≈ 0,29
```

Wagi decydują, na co neuron "zwraca uwagę": duża dodatnia waga znaczy "im więcej tego wejścia, tym mocniej reaguję",
ujemna "tym słabiej", bliska zera "to wejście mnie nie obchodzi".

**Funkcja aktywacji** to tu **tanh** (tangens hiperboliczny). "Spłaszcza" każdą liczbę do przedziału od -1 do 1:
duże liczby dają prawie 1, bardzo ujemne prawie -1, a w okolicy zera zachowuje się prawie jak zwykłe przepisanie
wartości. Bez takiej nieliniowej funkcji cała sieć, nieważne jak duża, umiałaby liczyć tylko proste zależności typu
"a·x + b". Z nią potrafi wyrazić rzeczy w rodzaju "jeśli piłka jest blisko i po lewej, to...".

### Sieć: neurony w warstwach

W tej aplikacji sieć ma trzy warstwy:

```
   6 wejść              8 neuronów ukrytych         3 wyjścia
 (co widzi paletka)         (tanh)              (jeden na każdy ruch)

  paletka x      ─┐                               ┌─▶  "w lewo"
  piłka x        ─┤      ┌───┐ ┌───┐ ... ┌───┐    ├─▶  "stój"
  piłka y        ─┼────▶ │ ○ │ │ ○ │     │ ○ │ ───┤
  prędkość x     ─┤      └───┘ └───┘     └───┘    └─▶  "w prawo"
  prędkość y     ─┤
  piłka − paletka─┘
```

Każdy neuron ukryty patrzy na wszystkie 6 wejść, a każde wyjście na wszystkie 8 neuronów ukrytych. Paletka wykonuje
ruch, którego wyjście jest **największe** (funkcja `EvolutionTrainer::decide()`).

Wejścia są przeskalowane tak, żeby były mniej więcej między -1 a 1 (np. pozycja 0..1 zamieniona na -1..1). Małe sieci
dużo łatwiej "dostroić", gdy wszystkie wejścia są podobnej wielkości.

Ile jest tu liczb do ustawienia? Warstwa ukryta: 8 neuronów × (6 wag + 1 bias) = 56. Warstwa wyjściowa:
3 × (8 + 1) = 27. Razem **83 liczby**. Od tych 83 liczb zależy całe zachowanie gracza. Losowe liczby dają gracza, który
jeździ bez sensu. Dobrze dobrane dają mistrza Ponga. Pytanie brzmi: **jak znaleźć dobre 83 liczby?**

W "zwykłym" uczeniu głębokim liczy się do tego pochodne (algorytm _backpropagation_). Tutaj zrobimy coś znacznie
prostszego: pozwolimy działać ewolucji.

## Część 2: ewolucja

### Genom

83 liczby sieci, wypisane po kolei w jednej długiej liście, nazywamy **genomem** (funkcja
`NeuralNetwork::parameters()`). Tak jak DNA opisuje organizm, genom opisuje gracza. Można go skopiować, zmienić i z
powrotem "wszczepić" do sieci (`set_parameters()`).

### Jedno pokolenie

1. **Narodziny.** Na samym początku 25 sieci dostaje całkowicie losowe liczby z przedziału -1..1.
2. **Próba sił.** Wszystkie 25 grają jednocześnie, każda w swoją osobną grę. To te półprzezroczyste piłki i paletki na
   ekranie, a najlepsza w danej chwili jest wyróżniona. **Wszystkie dostają dokładnie te same serwy**: inaczej jedna
   sieć mogłaby wygrać tylko dlatego, że miała łatwiejsze piłki.
3. **Koniec gry** dla danej sieci: po 3 wypuszczonych piłkach albo 50 odbiciach. Całe pokolenie kończy się, gdy
   wszyscy skończą albo minie 60 sekund czasu gry.
4. **Ocena** (ang. _fitness_, "przystosowanie"): liczba odbić. Nic więcej.
5. **Selekcja i rozmnażanie** (funkcja `next_generation()`):
   - sieci są sortowane od najlepszej,
   - **5 najlepszych przechodzi do następnego pokolenia bez zmian** (to tzw. **elitaryzm**: dzięki niemu najlepszy
     znaleziony gracz nigdy nie ginie),
   - pozostałe 20 miejsc wypełniają **dzieci**: kopia losowo wybranej sieci z pierwszej dziesiątki, w której każda z
     83 liczb ma 20% szansy na **mutację**, czyli dodanie małej losowej wartości (średnio ok. ±0,3).
6. Wróć do punktu 2 z nowym pokoleniem.

### Dlaczego to działa

To trochę jak szukanie najwyższego punktu w górach we mgle. Nie widzisz szczytu, ale możesz zrobić kilka losowych
kroków w różne strony, sprawdzić, który poprowadził najwyżej, i stamtąd próbować dalej. Mutacje to te losowe kroki,
selekcja wybiera ten prowadzący w górę, a elitaryzm pilnuje, żeby nie zgubić najlepszego miejsca, w którym już byliśmy.

Większość mutacji psuje gracza albo nic nie zmienia. Ale wśród 20 dzieci często trafi się jedno, które gra **trochę
lepiej** niż rodzic. Ono przejdzie dalej, a jego dzieci zaczną już od tego lepszego miejsca. Małe ulepszenia się
**kumulują**: w testach od zera do gracza, który prawie nie wypuszcza piłek, dochodziło się zwykle w 3-40 pokoleniach (najczęściej ok. 15).

Ważne: ewolucja **nie wie, który ruch był dobry**. Ocenia tylko wynik całej gry. Problem opóźnionej nagrody w ogóle
jej nie dotyczy, bo nigdy nie próbuje przypisywać zasługi pojedynczym ruchom. To jej zaleta (prostota) i wada (marnuje
mnóstwo informacji, więc przy dużych sieciach jest bardzo nieefektywna).

### Ciekawostka z tego projektu: dlaczego tanh, a nie ReLU

Pierwotnie sieć używała popularnej funkcji **ReLU** (`max(0, x)`: ujemne liczby zamienia na zero). Okazało się, że przy
niektórych losowych startach cała populacja utykała: neurony ukryte dla każdej sytuacji dawały zero, więc sieć zawsze
wybierała ten sam ruch, np. "stój", niezależnie od tego, gdzie jest piłka. Mutacje rzadko wyciągały ją z tego stanu,
bo zmiana wag "martwego" neuronu nic nie zmienia. Ewolucja kręciła się w miejscu przez 80+ pokoleń.

tanh nie ma tego problemu (nigdy nie "gaśnie" całkowicie), więc każda mutacja coś zmienia w zachowaniu. Po tej zmianie
każdy z 10 testowanych startów dochodził do ok. 30 odbić najpóźniej w 42. pokoleniu. To dobry przykład, że w AI drobne decyzje
techniczne potrafią zdecydować o sukcesie.

## Co pokazuje ekran w trybie Neuroevolution

| Napis | Znaczenie |
| --- | --- |
| `generation` | Numer obecnego pokolenia. |
| `playing N of 25` | Ile sieci jeszcze gra w tym pokoleniu (reszta wypuściła już 3 piłki). |
| `hits now: best` | Najlepszy wynik w trwającym pokoleniu. |
| `last gen: best, avg` | Najlepszy i średni wynik poprzedniego pokolenia. |
| `best ever` | Rekord wszech czasów. Ten gracz jest Twoim przeciwnikiem w trybie _Play vs AI_. |
| wykres | Dwie linie: najlepszy i średni wynik każdego pokolenia. Średnia zwykle goni najlepszego, bo dzieci dziedziczą jego "geny". |

Wynik zatrzymuje się na ok. 34: to nie jest limit inteligencji, tylko **limit czasu**. W 60 sekund gry da się odbić
piłkę mniej więcej tyle razy, bo piłka po każdym odbiciu przyspiesza do pewnej granicy.

---

[← Q-learning](2-q-learning.md) · [README](../README.md) · [Dalej: porównanie i eksperymenty →](4-porownanie-i-eksperymenty.md)
