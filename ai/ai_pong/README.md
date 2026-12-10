# AI Pong

**English** · [Polski](docs/pl/README.md)

The paddle at the bottom of the screen teaches itself to play Pong, without a single line of code telling it _how_ to
play. The app shows two very different learning methods that can be switched on the fly and compared:

- **Q-learning** (reinforcement learning): one agent plays thousands of balls and records in a table which move paid
  off in which situation.
- **Neuroevolution** (genetic algorithm + neural network): 25 small neural networks play at the same time, the best
  ones "survive" and get slightly changed offspring.

Once the agent has learned, you can play against it in **Play vs AI**: you control the orange paddle at the top.

## Where to start reading

The explanations are written for someone who has never dealt with artificial intelligence. Read them in order:

1. [Basics: agent, environment, reward](docs/1-basics.md): what "learning" means for a program, and why Pong.
2. [Q-learning step by step](docs/2-q-learning.md): the Q table, the Bellman equation on numbers, exploration.
3. [Neuroevolution step by step](docs/3-neuroevolution.md): neuron, network, genome, selection and mutation.
4. [Comparison, experiments and glossary](docs/4-comparison-and-experiments.md): what to compare, what to change in the
   code to see how it works, and where to go next.

## Controls

| Action                    | Keyboard              | Mouse / touch                                  |
| ------------------------- | --------------------- | ---------------------------------------------- |
| Switch learning method    | `Tab`                 | _Q-learning_ / _Neuroevolution_ buttons        |
| Training speed            | `1` `2` `3` `4`       | _1x_ / _10x_ / _100x_ / _max_ buttons          |
| Train / play the agent    | `P`                   | _Train_ / _Play vs AI_ buttons                 |
| Pause                     | `Space`               | _Pause_ button                                 |
| Start learning from zero  | `R`                   | _Reset learning_ button                        |
| Your paddle (play mode)   | `←` `→` or `A` `D`    | hover the mouse over the field or drag a finger |
| Quit (native build)       | `Esc`                 |                                                |

_1x_ is real time (120 simulation steps per second). _max_ computes as much as fits in ~10 ms of every frame: Q-learning
then reaches 30-45 hits per ball within a few seconds. To _watch_ the learning, pick _100x_.

## Building and running

Like the rest of the repository (see the main [README](../../README.md)), the target is called `ai_pong`:

```bash
cmake --preset ninja && cmake --build --preset ninja --target ai_pong
cmake --preset emscripten && cmake --build --preset emscripten --target ai_pong   # WebAssembly build
```

Tests (native build only): `ai_learning_tests` check, among other things, that both methods really learn to hit the
ball.

## Code map

| File                                   | What it does                                                                    |
| -------------------------------------- | ------------------------------------------------------------------------------- |
| `core/pong_env.*`                      | The game itself, without graphics: the "environment". Fixed 1/120 s time step.  |
| `core/trainer.*`                       | Common interface of both learning methods (train, play, stats, chart).          |
| `core/q_learning_trainer.*`            | Q-learning: turning the game into a state, rewards, the learning loop.          |
| `core/evolution_trainer.*`             | Neuroevolution: a population of networks, evaluation, next generations.         |
| `../ai_common/q_table.*`               | Generic Q table and its update rule, unrelated to Pong.                         |
| `../ai_common/neural_network.*`        | Small neural network (layers, tanh) with its weights accessible as a "genome".  |
| `../ai_common/evolution.*`             | One step of a genetic algorithm: selection, elitism, mutation.                  |
| `pong_scene.*`, `text_cache.*`         | Window, drawing, buttons, chart, controls.                                      |
| `../_tests_/learning_tests/`           | Unit tests.                                                                     |

The learning logic (`core/`, `ai_common/`) knows nothing about windows or drawing. That makes it testable and lets it
run as fast as possible, while the graphics only "peek" at what is going on once per frame.
