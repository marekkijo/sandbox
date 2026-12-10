# 4. Comparison, experiments and glossary

[← Neuroevolution](3-neuroevolution.md) · [README](../README.md)

## Q-learning versus neuroevolution

| | Q-learning | Neuroevolution |
| --- | --- | --- |
| Family | Reinforcement learning (RL) | Genetic algorithm ("black box" optimization) |
| Who learns | One agent | A population of 25 players |
| What "knowledge" is | A table of 20,736 numbers | 83 weights of a neural network |
| What it learns from | From **every step** (a reward after every move) | Only from **the result of the whole game** |
| When it learns | During the game, after every move | Between games, once per generation |
| Description of the situation | Cut into bins (loses detail) | Exact numbers (loses nothing) |
| Does it generalize | No: every bin learns on its own | Yes: similar situations give similar network outputs |
| Strength | Makes good use of every experience | Very simple, needs no step-by-step reward design |
| Weakness | The table grows exponentially with the number of features | Wastes information, scales badly to large networks |
| On screen | One game, the paddle "shakes" at first (exploration) | 25 games at once, the best highlighted |

Both methods reach a similar level here. But in harder problems (camera images, a robot with 20 joints) neither of them
is enough in this simple form. Then the ideas are combined: a neural network (as in neuroevolution) trained step by
step from rewards (as in Q-learning). That is how DQN, PPO and similar algorithms work.

## Experiments to try yourself

The best way to understand why something works is to break it. Each of these experiments is a change of a single
number in the code. After the change, build the app, set _100x_ or _max_ and watch the chart.

**Q-learning** (`core/q_learning_trainer.hpp`, struct `QLearningSettings`):

1. **No exploration:** `epsilon_start{0.0f}`. From the start the agent picks the "best" move, which with an empty table
   is always the same one. Does it learn at all? (Hint: the distance penalty saves it a little. Also try it with
   `distance_penalty{0.0f}`.)
2. **Constant exploration:** `epsilon_decay{1.0f}`. ε stays at 100%. The table still learns (Q-learning can learn from
   someone else's random moves!), but the score on screen stays terrible, because the agent never uses its knowledge.
   Then switch to _Play vs AI_: there the agent plays without randomness. How does it play?
3. **Short-sightedness:** `gamma{0.9f}`. A reward 50 steps away is then worth 0.9⁵⁰ ≈ 0.005, almost nothing. The agent
   "cannot see" that far into the future. Compare with `0.99f`.
4. **No hint:** `distance_penalty{0.0f}`. Learning should be clearly slower (compare the shape of the chart).
5. **Too strong a hint:** `distance_penalty{1.0f}`. The distance penalty becomes more important than the hit itself.
   Does the agent play better or worse?
6. **Nervousness:** `alpha{1.0f}`. Every new experience completely overwrites the old one. The chart should become more
   "jagged".
7. **Resolution of the world** (`x_bins`, `y_bins`, `relative_x_edges`): fewer bins mean faster learning but a worse
   final score. More bins mean a better score but slower learning (more table rows to fill).

**Neuroevolution** (`core/evolution_trainer.hpp`, struct `EvolutionTrainerSettings`, and `../ai_common/evolution.hpp`,
struct `EvolutionSettings`):

1. **No elite:** `elite_count{0}`. The best player no longer passes on unchanged. Can the "best" score drop now?
2. **No mutation:** `mutation_probability{0.0f}`. Children are perfect copies of their parents. Nothing new appears, so
   the population stays at the level of the best random player of generation 1.
3. **Too strong mutations:** `mutation_strength{3.0f}`. Children are practically random, evolution turns into guessing.
4. **A small population:** `population{5u}`. Fewer attempts per generation, so slower progress and a higher chance of
   getting stuck.
5. **A smaller brain:** `hidden_neurons{2u}`. Are 2 neurons enough to play? And 1?
6. **Fairness:** in `EvolutionTrainer::start_generation()` give every network different serves (e.g.
   `serve_rngs_[i].seed(serve_seed_ + i)`). The evaluation turns into "luck" and evolution picks noticeably worse.

## Glossary

| Term | Explanation |
| --- | --- |
| **Artificial intelligence (AI)** | General name for programs doing tasks we associate with intelligence. A very broad term. |
| **Machine learning (ML)** | Part of AI: programs that improve based on data or experience instead of having written rules. |
| **Reinforcement learning (RL)** | A kind of ML in which an agent learns by trial and error from rewards. |
| **Agent** | The one who makes decisions (here: the bottom paddle). |
| **Environment** | The world the agent acts on (here: `PongEnv`). |
| **State** | The description of the current situation the agent gets. |
| **Action** | One of the agent's possible moves. |
| **Reward** | A number saying whether what happened was good or bad. |
| **Episode** | One game from start to finish. |
| **Policy** | The agent's recipe: which action to pick in a given state. |
| **Q value** | The estimate "how much reward I will collect if I do a in state s and then play as well as I can". |
| **ε (epsilon)** | Probability of a random move (exploration). |
| **α (alpha), learning rate** | How strongly one experience changes the knowledge. |
| **γ (gamma), discount** | How much less a reward in the future is worth than one now. |
| **Reward shaping** | Extra, small rewards hinting at the direction, to speed learning up. |
| **Discretization** | Turning continuous values (e.g. a position) into a finite number of bins. |
| **Neuron** | A function: weighted sum of the inputs + bias, passed through an activation function. |
| **Weight, bias** | Numbers inside a neuron. Their values decide how the network behaves. |
| **Activation function** | A non-linear function on a neuron's output (here tanh), which lets the network express complex relations. |
| **Genome** | All weights and biases of a network in one list. |
| **Fitness** | The score of how well an individual did (here: the number of hits). |
| **Selection** | Choosing the best individuals as parents. |
| **Elitism** | Carrying the best individuals unchanged into the next generation. |
| **Mutation** | A small random change of a genome. |
| **Crossover** | Combining the genomes of two parents. Deliberately left out here for simplicity. |
| **Backpropagation** | The standard way of training neural networks with derivatives. Not needed here, because evolution picks the weights. |
| **DQN** | _Deep Q-Network_: Q-learning in which a neural network replaces the table. |

## Where to go next

- **Book:** R. Sutton, A. Barto, _Reinforcement Learning: An Introduction_ (2nd ed., 2018). The canonical RL textbook,
  legally available for free on the authors' website. Chapter 6 describes exactly the Q-learning used here.
- **Course:** _Spinning Up in Deep RL_ (OpenAI). A good introduction to modern methods (DQN, PPO) with code.
- **Paper:** V. Mnih et al., _Playing Atari with Deep Reinforcement Learning_ (2013). The birth of DQN, Pong included.
- **Neuroevolution:** K. Stanley, R. Miikkulainen, _Evolving Neural Networks through Augmenting Topologies_ (NEAT, 2002)
  and T. Salimans et al., _Evolution Strategies as a Scalable Alternative to Reinforcement Learning_ (OpenAI, 2017).
- **The natural next step in this project:** replace the Q table with a small network (`ai_common/neural_network`) and
  train it with the Bellman rule using derivatives, i.e. a mini-DQN.

---

[← Neuroevolution](3-neuroevolution.md) · [README](../README.md)
