# 2. Q-learning krok po kroku

[← Podstawy](1-podstawy.md) · [README](../README.md) · [Dalej: neuroewolucja →](3-neuroewolucja.md)

Kod: `core/q_learning_trainer.cpp` (Pong) i `../ai_common/q_table.cpp` (sam algorytm).

## Idea w jednym zdaniu

Agent prowadzi **ściągawkę**: dla każdej sytuacji i każdego możliwego ruchu zapisuje liczbę mówiącą, **ile średnio
punktów (nagrody) zbierze, jeśli w tej sytuacji wykona ten ruch, a potem będzie grał najlepiej, jak umie**. Grając,
wybiera ruch z najwyższą liczbą, a po każdym kroku lekko poprawia ściągawkę.

Tę ściągawkę nazywa się **tabelą Q**, a liczbę w niej **wartością Q** (Q od ang. _quality_, czyli "jakość" ruchu).

## Krok 1: zamiana gry na skończoną listę sytuacji

Tabela musi mieć skończenie wiele wierszy. Tymczasem w grze piłka może być w nieskończenie wielu miejscach
(x = 0,31415..., 0,31416...). Dlatego **dzielimy świat na przegródki** (ang. _bins_), jak plansza do szachów.
Robi to funkcja `QLearningTrainer::state_of()`:

| Cecha | Ile przegródek | Jak |
| --- | --- | --- |
| Pozycja piłki w poziomie (x) | 12 | pole podzielone na 12 równych pasków |
| Pozycja piłki w pionie (y) | 12 | j.w. |
| Kierunek lotu piłki | 4 | w lewo/prawo × w górę/w dół |
| Gdzie jest piłka względem paletki | 12 | nierówne przegródki: drobne blisko paletki, grube daleko |

Razem: 12 × 12 × 4 × 12 = **6912 sytuacji** (stanów). Dla każdej są 3 ruchy, więc tabela ma **20 736 liczb**.
Na początku wszystkie są zerami: agent nic nie wie.

Dlaczego przegródki "względem paletki" są nierówne? Bo gdy piłka jest 40 cm obok, nie ma znaczenia, czy to 40 czy 45 cm:
i tak trzeba jechać w jej stronę. Ale gdy jest tuż obok, różnica 2 mm decyduje, czy trafimy krawędzią. Dokładność
dajemy tam, gdzie jest potrzebna.

Taki podział to **uproszczenie**: dwie trochę różne sytuacje trafiają do tej samej przegródki i agent traktuje je tak
samo. To główne ograniczenie tej metody (więcej na końcu rozdziału).

## Krok 2: wybór ruchu, czyli eksploracja kontra eksploatacja

Na początku tabela jest pusta (same zera), więc "najlepszy ruch" nic nie znaczy. Agent musi **próbować** różnych
ruchów, żeby w ogóle się dowiedzieć, co działa. Ale gdyby zawsze ruszał się losowo, nigdy nie wykorzystałby tego, czego
się nauczył.

To klasyczny dylemat **eksploracji** (próbuj nowego) i **eksploatacji** (rób to, co już wiesz, że działa). Ludzie mają
ten sam problem: iść do ulubionej restauracji czy spróbować nowej?

Rozwiązanie użyte tutaj nazywa się **ε-zachłannym wyborem** (ang. _epsilon-greedy_, funkcja
`QTable::epsilon_greedy_action()`):

- z prawdopodobieństwem **ε** (epsilon) wybierz ruch **losowy**,
- w przeciwnym razie wybierz ruch z **najwyższą wartością Q**.

ε zaczyna od 1 (100% losowo), a po każdym epizodzie jest mnożony przez 0,995. Po 500 epizodach to ok. 8%, a po ~900
zatrzymuje się na 1%. Na ekranie widać to jako `exploration`. Na początku paletka trzęsie się chaotycznie, a potem
coraz pewniej jeździ pod piłkę.

## Krok 3: nauka, czyli równanie Bellmana

To serce całego algorytmu. Po każdym kroku agent zna:

- stan, w którym był (**s**),
- ruch, który wykonał (**a**),
- nagrodę, którą dostał (**r**),
- stan, w którym się znalazł (**s'**).

I poprawia jedną liczbę w tabeli (funkcja `QTable::update()`):

```
cel        = r + γ · (największa wartość Q w nowym stanie s')
Q(s, a)   ←  Q(s, a) + α · (cel − Q(s, a))
```

Po polsku: _"ruch a w sytuacji s jest wart tyle, ile nagroda, którą dał od razu, plus to, co da się zdobyć dalej z
miejsca, w które mnie zaprowadził"_. A ponieważ jedno doświadczenie może być przypadkiem, nie nadpisujemy starej
wartości, tylko **przesuwamy ją trochę w stronę celu**.

Dwa parametry:

- **α (alfa), szybkość uczenia = 0,2.** Jaką część różnicy poprawiamy naraz. α = 1 oznacza "wierz tylko ostatniemu
  doświadczeniu", α = 0 oznacza "niczego się nie ucz". 0,2 to kompromis między szybkością a odpornością na przypadek.
- **γ (gamma), dyskonto = 0,99.** Ile warta jest nagroda, która przyjdzie krok później. Nagroda za 100 kroków jest
  warta 0,99¹⁰⁰ ≈ 0,37 nagrody natychmiastowej. Dzięki temu agent woli odbić piłkę wcześniej niż później i suma nie
  rośnie w nieskończoność. Ale 0,99 to dość dużo, by sięgnąć wzrokiem ~100 kroków naprzód, czyli tyle, ile leci piłka.

Jeśli epizod się skończył (piłka wypadła), to "dalej" już nic nie ma, więc cel to po prostu r.

### Przykład na liczbach: jak nagroda "wędruje wstecz"

Weźmy trzy kolejne sytuacje tuż przed odbiciem: **A → B → C**, a w C paletka odbija piłkę (nagroda +1).
Na początku w tabeli same zera. Pomińmy dla jasności małą karę za odległość.

**Pierwsza piłka, w której agent przypadkiem zagra A → B → C → odbicie:**

- Krok A→B: nagroda 0, najlepsze Q w B = 0. Cel = 0. Q(A) zostaje 0.
- Krok B→C: nagroda 0, najlepsze Q w C = 0. Cel = 0. Q(B) zostaje 0.
- Krok C→odbicie: nagroda **+1**. Cel = 1 + 0,99 · 0 = 1. Q(C) = 0 + 0,2 · (1 − 0) = **0,2**.

Agent nauczył się tylko jednego: _ruch w sytuacji C był dobry_.

**Druga taka piłka:**

- Krok A→B: cel = 0. Q(A) = 0.
- Krok B→C: najlepsze Q w C to już 0,2! Cel = 0 + 0,99 · 0,2 = 0,198. Q(B) = 0 + 0,2 · 0,198 ≈ **0,04**.
- Krok C→odbicie: cel = 1. Q(C) = 0,2 + 0,2 · (1 − 0,2) = **0,36**.

**Trzecia taka piłka:** Q(A) ≈ 0,008, Q(B) ≈ 0,10, Q(C) ≈ 0,49.

Widać, jak informacja "tu jest nagroda" **rozlewa się wstecz** po kolejnych sytuacjach, z każdą piłką o jeden krok
dalej. Po tysiącach piłek dociera aż do momentu serwu. Wtedy już w chwili, gdy piłka jest wysoko, w tabeli widać, że
jazda w jej stronę jest warta więcej niż jazda w przeciwną. To właśnie rozwiązanie [problemu opóźnionej
nagrody](1-podstawy.md#problem-opóźnionej-nagrody).

Tak samo działa kara -1: sytuacje, które prowadzą do wypuszczenia piłki, dostają coraz niższe wartości, a agent
zaczyna ich unikać.

## Podpowiedź w nagrodzie (_reward shaping_)

Z samymi +1 i -1 agent też się uczy, ale wolno, bo przez ~100 kroków lotu piłki nie dostaje **żadnej** informacji.
Dlatego, gdy piłka spada, agent dostaje w każdym kroku drobną karę proporcjonalną do odległości paletki od piłki
(`distance_penalty = 0,01`, czyli najwyżej ok. -0,01 na krok). To jak "ciepło-zimno" w zabawie w szukanie.

Kara jest **sto razy mniejsza** niż za wypuszczenie piłki, więc nie zmienia tego, co jest naprawdę ważne. Tylko
przyspiesza naukę. W testach przy tym samym czasie treningu (ok. 500 minut gry) średnia liczba odbić wzrosła z ok. 5-10 do ok. 35.

Uwaga, to broń obosieczna: zbyt mocna podpowiedź może nauczyć agenta czegoś innego, niż chcieliśmy (np. "trzymaj się
pod piłką" zamiast "odbijaj"). Tutaj oba cele są prawie tym samym, więc jest bezpiecznie.

## Dlaczego to w ogóle działa

Matematycy udowodnili (C. Watkins, P. Dayan, 1992), że Q-learning **zawsze** znajduje najlepszą politykę, jeśli:

1. każdą parę (sytuacja, ruch) wypróbuje się wystarczająco wiele razy (do tego służy eksploracja),
2. szybkość uczenia α odpowiednio maleje w czasie,
3. stan opisuje świat w pełni (cała potrzebna informacja jest w stanie).

W praktyce (i w tym projekcie) punkty 2 i 3 są spełnione tylko w przybliżeniu: α jest stałe, a przegródki gubią
szczegóły. Dlatego agent gra bardzo dobrze, ale nie idealnie: czasem nie trafia piłki, która leci bardzo szybko i
skośnie, bo dwie różne sytuacje wpadły mu do tej samej przegródki.

## Co pokazuje ekran w trybie Q-learning

| Napis | Znaczenie |
| --- | --- |
| `episode` | Ile piłek (epizodów) agent już rozegrał. |
| `hits now, best` | Odbicia w obecnym epizodzie i rekord. Epizod jest ucinany przy 50 odbiciach. |
| `avg hits (last 100)` | Średnia liczba odbić w ostatnich 100 epizodach: główna miara postępu. |
| `exploration` | Obecne ε, czyli jaki procent ruchów jest losowy. |
| `states seen` | Jaki procent z 6912 sytuacji agent już choć raz widział. Nie dojdzie do 100%, bo niektóre sytuacje są w tej grze niemożliwe. |
| wykres | `avg hits` zapisywane co 10 epizodów. Typowy kształt: płasko przy zerze, potem gwałtowny wzrost i plateau. |

## Ograniczenia, czyli co dalej

Tabela działa, bo opis sytuacji jest mały. Gdyby dodać prędkość piłki (np. 5 przegródek) i pozycję przeciwnika
(12 przegródek), tabela urosłaby 60 razy. A gdyby stanem był cały obraz ekranu, jak w grach Atari, liczba możliwych
sytuacji byłaby większa niż liczba atomów we wszechświecie. To się nazywa **przekleństwo wymiarowości**.

Rozwiązanie: zamiast tabeli użyć **sieci neuronowej**, która dla dowolnej sytuacji _oszacuje_ wartości Q, i to
rozsądnie także dla sytuacji, których nigdy nie widziała. Tak powstał **DQN** (_Deep Q-Network_, DeepMind 2013), od
którego zaczęła się współczesna fala RL. Wzór uczenia zostaje ten sam, zmienia się tylko "ściągawka".

---

[← Podstawy](1-podstawy.md) · [README](../README.md) · [Dalej: neuroewolucja →](3-neuroewolucja.md)
