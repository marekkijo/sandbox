# 1. Podstawy: agent, środowisko, nagroda

[← README](../README.md) · [Dalej: Q-learning →](2-q-learning.md)

## Zwykły program kontra program, który się uczy

W zwykłym programie to programista pisze reguły. Gdyby paletka w Pongu była sterowana "na sztywno", kod wyglądałby
mniej więcej tak:

```cpp
if (pilka.x < paletka.x) { jedz_w_lewo(); } else { jedz_w_prawo(); }
```

To działa, ale tylko dlatego, że **człowiek** wiedział, jak grać, i zapisał tę wiedzę w kodzie.

W uczeniu maszynowym (ang. _machine learning_) odwracamy sytuację. Programista **nie pisze**, jak grać. Pisze tylko:

1. jak wygląda gra (zasady, fizyka),
2. co program może zrobić (ruszyć paletkę w lewo, w prawo albo stać),
3. **co jest dobre, a co złe** (odbicie piłki dobre, wypuszczenie piłki złe),
4. **sposób**, w jaki program ma poprawiać swoje zachowanie na podstawie doświadczeń.

Reszta, czyli konkretne "jeśli piłka jest tu, a leci tam, to jedź w lewo", wyłania się sama z tysięcy prób.
W tym projekcie nigdzie w kodzie uczenia nie ma reguły "jedź pod piłkę". A mimo to po chwili paletka właśnie to robi.

## Słowa, które będą się powtarzać

Uczenie ze wzmocnieniem (ang. _reinforcement learning_, w skrócie RL) ma swój stały słownik. Warto go poznać, bo te same
słowa pojawiają się w każdym artykule i kursie o RL, od Ponga po roboty i AlphaGo.

| Pojęcie | Znaczenie ogólne | W tym projekcie |
| --- | --- | --- |
| **Agent** | Ten, kto podejmuje decyzje i się uczy. | Niebieska paletka na dole. |
| **Środowisko** (_environment_) | Świat, w którym agent działa. Agent nie zna jego zasad, widzi tylko skutki. | Klasa `PongEnv`: piłka, ściany, paletka, fizyka. |
| **Stan** (_state_) | Opis sytuacji, który agent dostaje, zanim zdecyduje. | Gdzie jest piłka, w którą stronę leci, gdzie jest paletka. |
| **Akcja** (_action_) | To, co agent może zrobić w danej chwili. | `Left`, `Stay` albo `Right`. |
| **Nagroda** (_reward_) | Liczba mówiąca "to było dobre" (dodatnia) albo "to było złe" (ujemna). | +1 za odbicie, -1 za wypuszczenie piłki. |
| **Krok** (_step_) | Jedno "tyknięcie" świata: agent wybiera akcję, świat się zmienia, agent dostaje nagrodę. | 1/120 sekundy czasu gry. |
| **Epizod** (_episode_) | Jedna "partia" od początku do końca. | Od serwu do wypuszczenia piłki (albo do 50 odbić). |
| **Polityka** (_policy_) | "Strategia" agenta: przepis, jaką akcję wybrać w jakim stanie. To jest właśnie to, czego się uczymy. | Tabela Q albo sieć neuronowa. |

Cała pętla uczenia ze wzmocnieniem wygląda zawsze tak samo:

```
        ┌──────────── stan, nagroda ────────────┐
        │                                       │
        ▼                                       │
   ┌─────────┐          akcja             ┌─────────────┐
   │  AGENT  │ ─────────────────────────▶ │ ŚRODOWISKO  │
   └─────────┘                            └─────────────┘
```

1. Agent patrzy na **stan**.
2. Wybiera **akcję** według swojej obecnej **polityki**.
3. Środowisko robi jeden **krok** i zwraca nowy stan oraz **nagrodę**.
4. Agent **poprawia** politykę na podstawie tego, co się stało.
5. Wróć do punktu 1. Miliony razy.

W kodzie odpowiada temu pętla w `QLearningTrainer::train()` (plik `core/q_learning_trainer.cpp`). Ma dosłownie
trzy ponumerowane kroki w komentarzach.

## Dlaczego nagroda jest tak ważna

Nagroda to **jedyna** informacja o tym, czego chcemy. Agent nie rozumie słowa "Pong" ani "odbijaj piłkę". Rozumie
tylko, że pewne sytuacje dają +1, a inne -1, i próbuje zebrać w sumie jak najwięcej.

To bywa zdradliwe. Gdybyśmy na przykład dawali nagrodę za "stanie w miejscu", agent nauczyłby się stać w miejscu,
a nie grać. Dobór nagrody to w praktyce jedna z najtrudniejszych części RL. W tym projekcie jest bardzo prosta:

- **+1**, gdy paletka odbije piłkę,
- **-1**, gdy piłka wyleci dołem,
- **mała kara** (najwyżej ok. -0,01) za to, że paletka jest daleko od piłki, która właśnie spada. To tzw. _reward shaping_,
  czyli "podpowiedź" przyspieszająca naukę. Dokładnie wyjaśnia ją [rozdział o Q-learningu](2-q-learning.md#podpowiedź-w-nagrodzie-reward-shaping).

## Problem opóźnionej nagrody

Tu leży sedno trudności. Nagroda przychodzi **późno**. Paletka musi zacząć jechać we właściwą stronę, kiedy piłka jest
jeszcze wysoko, ale +1 albo -1 dostaje dopiero, gdy piłka doleci na dół, czyli często ponad 100 kroków później.
Który z tych 100 ruchów był dobry, a który zły? To się nazywa **problem przypisania zasługi** (ang. _credit assignment
problem_).

Obie metody w tej aplikacji rozwiązują go inaczej:

- **Q-learning** "przesuwa" informację o nagrodzie wstecz, krok po kroku, od chwili odbicia do coraz wcześniejszych
  sytuacji. Po wielu epizodach nawet sytuacja "piłka wysoko, leci w lewo, paletka po prawej" ma w tabeli zapisane, że
  jazda w lewo opłaca się bardziej. Jak to dokładnie działa, pokazuje [rozdział 2](2-q-learning.md).
- **Neuroewolucja** w ogóle nie patrzy na pojedyncze ruchy. Ocenia tylko **cały wynik gry** (ile odbić) i rozmnaża
  tych, którym poszło najlepiej. Szczegóły są w [rozdziale 3](3-neuroewolucja.md).

## Dlaczego akurat Pong

- **Prosty świat:** jedna piłka, ściany, paletka. Cała fizyka to ok. 100 linijek (`core/pong_env.cpp`).
- **Mało akcji:** tylko 3, więc agent może wypróbować wszystkie.
- **Jasna nagroda:** odbił albo nie odbił.
- **Widać postęp gołym okiem:** na początku paletka miota się losowo, po chwili jeździ pod piłkę.
- **Historia:** gry Atari (w tym Pong) były poligonem, na którym w 2013-2015 firma DeepMind pokazała, że jeden
  algorytm RL potrafi nauczyć się wielu gier z samego obrazu ekranu. To był początek współczesnej fali RL.

## Ważny szczegół techniczny: stały krok czasu

Klasa `PongEnv` zawsze przesuwa świat o dokładnie **1/120 sekundy**, niezależnie od tego, ile klatek na sekundę rysuje
ekran. W pierwotnej wersji programu fizyka zależała od czasu klatki, przez co ta sama akcja dawała różne skutki na
szybszym i wolniejszym komputerze. Dla uczenia to zabójcze: agent musi móc polegać na tym, że świat reaguje
**powtarzalnie**.

Stały krok ma jeszcze jedną zaletę: symulację można liczyć **szybciej niż w czasie rzeczywistym**. Przycisk _max_ nie
rysuje każdego kroku, tylko liczy ich setki tysięcy na sekundę, a ekran co klatkę pokazuje jedynie aktualny stan.
Godzina gry trwa wtedy ułamek sekundy.

---

[← README](../README.md) · [Dalej: Q-learning →](2-q-learning.md)
