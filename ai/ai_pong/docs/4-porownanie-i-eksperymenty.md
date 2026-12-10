# 4. Porównanie, eksperymenty i słowniczek

[← Neuroewolucja](3-neuroewolucja.md) · [README](../README.md)

## Q-learning a neuroewolucja

| | Q-learning | Neuroewolucja |
| --- | --- | --- |
| Rodzina | Uczenie ze wzmocnieniem (RL) | Algorytm genetyczny (optymalizacja "czarnej skrzynki") |
| Kto się uczy | Jeden agent | Populacja 25 graczy |
| Czym jest "wiedza" | Tabela 20 736 liczb | 83 wagi sieci neuronowej |
| Z czego się uczy | Z **każdego kroku** (nagroda po każdym ruchu) | Tylko z **wyniku całej gry** |
| Kiedy się uczy | W trakcie gry, po każdym ruchu | Między grami, raz na pokolenie |
| Opis sytuacji | Pocięty na przegródki (traci szczegóły) | Dokładne liczby (nic nie traci) |
| Czy uogólnia | Nie: każda przegródka uczy się osobno | Tak: podobne sytuacje dają podobne wyjścia sieci |
| Mocna strona | Dobrze wykorzystuje każde doświadczenie | Bardzo prosta, nie potrzebuje projektowania nagrody krok po kroku |
| Słaba strona | Rozmiar tabeli rośnie wykładniczo z liczbą cech | Marnuje informację, źle się skaluje do dużych sieci |
| Na ekranie | Jedna gra, paletka na początku "drży" (eksploracja) | 25 gier naraz, najlepsza wyróżniona |

Obie metody dochodzą tu do podobnego poziomu. Ale w trudniejszych problemach (obraz z kamery, robot z 20 stawami)
żadna z nich w tej prostej postaci nie wystarcza. Wtedy łączy się idee: sieć neuronowa (jak w neuroewolucji) uczona
krok po kroku z nagród (jak w Q-learningu). Tak działają DQN, PPO i podobne algorytmy.

## Eksperymenty do zrobienia samemu

Najlepszy sposób, żeby zrozumieć, dlaczego coś działa, to to popsuć. Każdy z tych eksperymentów to zmiana jednej liczby
w kodzie. Po zmianie zbuduj aplikację, ustaw _100x_ albo _max_ i patrz na wykres.

**Q-learning** (`core/q_learning_trainer.hpp`, struktura `QLearningSettings`):

1. **Bez eksploracji:** `epsilon_start{0.0f}`. Agent od początku wybiera "najlepszy" ruch, czyli przy pustej tabeli
   zawsze ten sam. Czy w ogóle się nauczy? (Podpowiedź: kara za odległość trochę go ratuje. Spróbuj też z
   `distance_penalty{0.0f}`.)
2. **Ciągła eksploracja:** `epsilon_decay{1.0f}`. ε zostaje na 100%. Tabela i tak się uczy (Q-learning potrafi uczyć się
   z cudzych, losowych ruchów!), ale wynik na ekranie zostanie fatalny, bo agent nigdy nie korzysta z wiedzy. Przełącz
   wtedy na _Play vs AI_: tam agent gra bez losowości. Jak gra?
3. **Krótkowzroczność:** `gamma{0.9f}`. Nagroda za 50 kroków jest wtedy warta 0,9⁵⁰ ≈ 0,005, czyli prawie nic.
   Agent "nie widzi" tak daleko w przyszłość. Porównaj z `0.99f`.
4. **Bez podpowiedzi:** `distance_penalty{0.0f}`. Nauka powinna być wyraźnie wolniejsza (porównaj kształt wykresu).
5. **Za mocna podpowiedź:** `distance_penalty{1.0f}`. Kara za odległość staje się ważniejsza niż samo odbicie.
   Czy agent gra lepiej, czy gorzej?
6. **Nerwowość:** `alpha{1.0f}`. Każde nowe doświadczenie całkowicie nadpisuje stare. Wykres powinien być bardziej
   "poszarpany".
7. **Rozdzielczość świata** (`x_bins`, `y_bins`, `relative_x_edges`): mniej przegródek to szybsza nauka, ale gorszy
   wynik końcowy. Więcej przegródek to lepszy wynik, ale wolniejsza nauka (więcej wierszy tabeli do wypełnienia).

**Neuroewolucja** (`core/evolution_trainer.hpp`, struktura `EvolutionTrainerSettings`, oraz
`../ai_common/evolution.hpp`, struktura `EvolutionSettings`):

1. **Bez elity:** `elite_count{0}`. Najlepszy gracz nie przechodzi dalej bez zmian. Czy wynik "best" może teraz spadać?
2. **Brak mutacji:** `mutation_probability{0.0f}`. Dzieci są idealnymi kopiami rodziców. Nic nowego nie powstaje,
   więc populacja zostaje na poziomie najlepszego losowego gracza z pokolenia 1.
3. **Za silne mutacje:** `mutation_strength{3.0f}`. Dzieci są praktycznie losowe, ewolucja zamienia się w zgadywanie.
4. **Mała populacja:** `population{5u}`. Mniej prób na pokolenie, więc wolniejszy postęp i większa szansa utknięcia.
5. **Mniejszy mózg:** `hidden_neurons{2u}`. Czy 2 neurony wystarczą, żeby grać? A 1?
6. **Uczciwość:** w `EvolutionTrainer::start_generation()` daj każdej sieci inne serwy (np.
   `serve_rngs_[i].seed(serve_seed_ + i)`). Ocena staje się "szczęściem", a ewolucja wyraźnie gorzej wybiera.

## Słowniczek

| Pojęcie | Wyjaśnienie |
| --- | --- |
| **Sztuczna inteligencja (AI)** | Ogólna nazwa programów wykonujących zadania, które kojarzymy z inteligencją. Bardzo szerokie pojęcie. |
| **Uczenie maszynowe (ML)** | Część AI: programy, które poprawiają się na podstawie danych lub doświadczeń, zamiast mieć zapisane reguły. |
| **Uczenie ze wzmocnieniem (RL)** | Rodzaj ML, w którym agent uczy się metodą prób i błędów na podstawie nagród. |
| **Agent** | Ten, kto podejmuje decyzje (tu: dolna paletka). |
| **Środowisko** | Świat, na który agent działa (tu: `PongEnv`). |
| **Stan** | Opis bieżącej sytuacji, który dostaje agent. |
| **Akcja** | Jeden z możliwych ruchów agenta. |
| **Nagroda** | Liczba mówiąca, czy to, co się stało, było dobre czy złe. |
| **Epizod** | Jedna rozgrywka od początku do końca. |
| **Polityka** | Przepis agenta: jaką akcję wybrać w danym stanie. |
| **Wartość Q** | Ocena "ile nagrody zbiorę, jeśli w stanie s zrobię a, a potem będę grał najlepiej". |
| **ε (epsilon)** | Prawdopodobieństwo losowego ruchu (eksploracji). |
| **α (alfa), learning rate** | Jak mocno jedno doświadczenie zmienia wiedzę. |
| **γ (gamma), dyskonto** | Ile mniej warta jest nagroda w przyszłości niż teraz. |
| **Reward shaping** | Dodatkowe, małe nagrody podpowiadające kierunek, by przyspieszyć naukę. |
| **Dyskretyzacja** | Zamiana ciągłych wartości (np. pozycji) na skończoną liczbę przegródek. |
| **Neuron** | Funkcja: ważona suma wejść + bias, przepuszczona przez funkcję aktywacji. |
| **Waga, bias** | Liczby wewnątrz neuronu. Ich wartości decydują o zachowaniu sieci. |
| **Funkcja aktywacji** | Nieliniowa funkcja na wyjściu neuronu (tu tanh), dzięki której sieć może wyrażać złożone zależności. |
| **Genom** | Wszystkie wagi i biasy sieci w jednej liście. |
| **Fitness** | Ocena, jak dobrze poradził sobie osobnik (tu: liczba odbić). |
| **Selekcja** | Wybór najlepszych osobników na rodziców. |
| **Elitaryzm** | Przenoszenie najlepszych bez zmian do następnego pokolenia. |
| **Mutacja** | Losowa, drobna zmiana genomu. |
| **Krzyżowanie** (_crossover_) | Łączenie genomów dwóch rodziców. Tu celowo pominięte dla prostoty. |
| **Backpropagation** | Standardowy sposób uczenia sieci neuronowych za pomocą pochodnych. Tutaj niepotrzebny, bo wagi dobiera ewolucja. |
| **DQN** | _Deep Q-Network_: Q-learning, w którym tabelę zastępuje sieć neuronowa. |

## Dokąd iść dalej

- **Książka:** R. Sutton, A. Barto, _Reinforcement Learning: An Introduction_ (2. wyd., 2018). Kanoniczny podręcznik RL,
  legalnie dostępny za darmo na stronie autorów. Rozdział 6 opisuje dokładnie ten Q-learning, co tutaj.
- **Kurs:** _Spinning Up in Deep RL_ (OpenAI). Dobre wprowadzenie do nowoczesnych metod (DQN, PPO) z kodem.
- **Artykuł:** V. Mnih i in., _Playing Atari with Deep Reinforcement Learning_ (2013). Narodziny DQN, w tym Pong.
- **Neuroewolucja:** K. Stanley, R. Miikkulainen, _Evolving Neural Networks through Augmenting Topologies_ (NEAT, 2002)
  oraz T. Salimans i in., _Evolution Strategies as a Scalable Alternative to Reinforcement Learning_ (OpenAI, 2017).
- **Naturalny następny krok w tym projekcie:** zastąpić tabelę Q małą siecią (`ai_common/neural_network`) i uczyć ją
  wzorem Bellmana z pochodnymi, czyli mini-DQN.

---

[← Neuroewolucja](3-neuroewolucja.md) · [README](../README.md)
