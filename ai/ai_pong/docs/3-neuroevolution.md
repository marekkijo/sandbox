# 3. Neuroevolution step by step

[← Q-learning](2-q-learning.md) · [README](../README.md) · [Next: comparison and experiments →](4-comparison-and-experiments.md)

Code: `core/evolution_trainer.cpp` (Pong), `../ai_common/neural_network.cpp` (the network) and
`../ai_common/evolution.cpp` (the genetic algorithm).

## The idea in one sentence

Instead of teaching one player, we make **25 random players**, let them play, **keep the best ones**, and replace the
rest with their **slightly changed copies**. Over and over, generation after generation, like in biological evolution.

A "player" here is a small **neural network**, and a "change" is a small change of the numbers inside it.

## Part 1: a neural network without the mystery

### A single neuron

A neuron is a very simple function. It takes a few numbers, multiplies each by its **weight**, adds everything up
together with a number called the **bias** (offset), and passes the result through an **activation function**:

```
output = activation(w1·x1 + w2·x2 + ... + wn·xn + b)
```

Example: a neuron with two inputs, weights w1 = 2, w2 = -1, bias b = 0.5. For inputs x1 = 0.3 and x2 = 0.8:

```
sum    = 2·0.3 + (−1)·0.8 + 0.5 = 0.6 − 0.8 + 0.5 = 0.3
output = tanh(0.3) ≈ 0.29
```

The weights decide what the neuron "pays attention to": a large positive weight means "the more of this input, the
stronger I react", a negative one "the weaker", one close to zero "I don't care about this input".

The **activation function** here is **tanh** (hyperbolic tangent). It "squashes" any number into the range -1 to 1:
large numbers give almost 1, very negative ones almost -1, and around zero it behaves almost like copying the value.
Without such a non-linear function the whole network, no matter how big, could only compute simple relations like
"a·x + b". With it, it can express things like "if the ball is close and on the left, then...".

### A network: neurons in layers

In this app the network has three layers:

```
   6 inputs              8 hidden neurons           3 outputs
 (what the paddle sees)       (tanh)              (one per move)

  paddle x       ─┐                               ┌─▶  "left"
  ball x         ─┤      ┌───┐ ┌───┐ ... ┌───┐    ├─▶  "stay"
  ball y         ─┼────▶ │ ○ │ │ ○ │     │ ○ │ ───┤
  velocity x     ─┤      └───┘ └───┘     └───┘    └─▶  "right"
  velocity y     ─┤
  ball − paddle  ─┘
```

Every hidden neuron looks at all 6 inputs, and every output at all 8 hidden neurons. The paddle makes the move whose
output is the **largest** (`EvolutionTrainer::decide()`).

The inputs are scaled to lie roughly between -1 and 1 (e.g. a position 0..1 becomes -1..1). Small networks are much
easier to "tune" when all inputs are of similar size.

How many numbers are there to set? Hidden layer: 8 neurons × (6 weights + 1 bias) = 56. Output layer:
3 × (8 + 1) = 27. Together **83 numbers**. The whole behaviour of the player depends on these 83 numbers. Random numbers
give a player that moves aimlessly. Well chosen ones give a Pong master. The question is: **how do you find good 83
numbers?**

In "regular" deep learning this is done with derivatives (the _backpropagation_ algorithm). Here we do something much
simpler: we let evolution do the work.

## Part 2: evolution

### The genome

The 83 numbers of a network, written one after another in one long list, are called the **genome**
(`NeuralNetwork::parameters()`). Just as DNA describes an organism, the genome describes a player. It can be copied,
changed and "implanted" back into a network (`set_parameters()`).

### One generation

1. **Birth.** At the very beginning the 25 networks get completely random numbers from -1..1.
2. **Trial.** All 25 play at the same time, each in its own game. Those are the semi-transparent balls and paddles on
   screen, with the current best one highlighted. **They all get exactly the same serves**: otherwise a network could
   win only because it got easier balls.
3. **End of the game** for a network: after 3 missed balls or 50 hits. The whole generation ends when everyone is done
   or after 60 seconds of game time.
4. **Evaluation** (_fitness_): the number of hits. Nothing else.
5. **Selection and breeding** (`next_generation()`):
   - the networks are sorted from the best,
   - **the 5 best go to the next generation unchanged** (this is **elitism**: thanks to it the best player found so far
     is never lost),
   - the other 20 places are filled with **children**: a copy of a randomly chosen network from the top ten, in which
     each of the 83 numbers has a 20% chance of **mutation**, i.e. adding a small random value (on average about ±0.3).
6. Back to point 2 with the new generation.

### Why it works

It is a bit like looking for the highest point in the mountains in fog. You cannot see the peak, but you can take a few
random steps in different directions, check which one led highest, and continue from there. Mutations are the random
steps, selection picks the one leading uphill, and elitism makes sure we never lose the best place we have reached.

Most mutations make the player worse or change nothing. But among 20 children there is often one that plays **a little
better** than its parent. It moves on, and its children start from that better place. Small improvements
**accumulate**: in tests, getting from zero to a player that almost never misses usually took 3-40 generations (most
often about 15).

Important: evolution **does not know which move was good**. It only judges the result of the whole game. The delayed
reward problem does not concern it at all, because it never tries to assign credit to single moves. That is its
advantage (simplicity) and its weakness (it wastes a lot of information, so with large networks it is very
inefficient).

### A story from this project: why tanh and not ReLU

Originally the network used the popular **ReLU** function (`max(0, x)`: negative numbers become zero). It turned out
that with some random starts the whole population got stuck: the hidden neurons gave zero for every situation, so the
network always picked the same move, e.g. "stay", no matter where the ball was. Mutations rarely got it out of there,
because changing the weights of a "dead" neuron changes nothing. Evolution went round in circles for 80+ generations.

tanh does not have this problem (it never "switches off" completely), so every mutation changes something in the
behaviour. After this change each of the 10 tested starts reached about 30 hits by generation 42 at the latest. A good
example that in AI small technical decisions can decide success.

## What the screen shows in Neuroevolution mode

| Label | Meaning |
| --- | --- |
| `generation` | Number of the current generation. |
| `playing N of 25` | How many networks are still playing in this generation (the rest have already missed 3 balls). |
| `hits now: best` | The best score in the current generation. |
| `last gen: best, avg` | The best and the average score of the previous generation. |
| `best ever` | The all-time record. This player is your opponent in _Play vs AI_. |
| chart | Two lines: the best and the average score of every generation. The average usually chases the best, because the children inherit its "genes". |

The score stops at about 34: that is not a limit of intelligence but a **time limit**. In 60 seconds of play the ball
can be hit about that many times, because it speeds up after every hit, up to a limit.

---

[← Q-learning](2-q-learning.md) · [README](../README.md) · [Next: comparison and experiments →](4-comparison-and-experiments.md)
