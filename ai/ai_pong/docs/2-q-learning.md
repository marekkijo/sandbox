# 2. Q-learning step by step

[← Basics](1-basics.md) · [README](../README.md) · [Next: neuroevolution →](3-neuroevolution.md)

Code: `core/q_learning_trainer.cpp` (Pong) and `../ai_common/q_table.cpp` (the algorithm itself).

## The idea in one sentence

The agent keeps a **cheat sheet**: for every situation and every possible move it writes down a number saying **how
many points (reward) it will collect on average if it makes this move in this situation and then plays as well as it
can**. While playing it picks the move with the highest number, and after every step it slightly corrects the sheet.

This cheat sheet is called the **Q table**, and the number in it the **Q value** (Q for _quality_ of a move).

## Step 1: turning the game into a finite list of situations

A table must have finitely many rows. In the game, however, the ball can be in infinitely many places
(x = 0.31415..., 0.31416...). So we **split the world into bins**, like a chessboard. `QLearningTrainer::state_of()`
does that:

| Feature | Bins | How |
| --- | --- | --- |
| Horizontal ball position (x) | 12 | the field split into 12 equal stripes |
| Vertical ball position (y) | 12 | likewise |
| Direction of the ball | 4 | left/right × up/down |
| Where the ball is relative to the paddle | 12 | uneven bins: fine near the paddle, coarse far away |

Together: 12 × 12 × 4 × 12 = **6912 situations** (states). Each has 3 moves, so the table holds **20,736 numbers**.
At the start all of them are zero: the agent knows nothing.

Why are the "relative to the paddle" bins uneven? Because when the ball is far to the side, it does not matter whether
it is 40 or 45 cm away: you have to move towards it either way. But when it is right next to the paddle, a difference
of 2 mm decides whether you hit it with the edge. Precision goes where it is needed.

Such a split is a **simplification**: two slightly different situations land in the same bin and the agent treats them
the same. This is the main limitation of the method (more at the end of the chapter).

## Step 2: picking a move, or exploration versus exploitation

At first the table is empty (all zeros), so "the best move" means nothing. The agent has to **try** different moves to
find out what works at all. But if it always moved randomly, it would never use what it has learned.

This is the classic dilemma of **exploration** (try something new) and **exploitation** (do what you already know
works). People have the same problem: go to your favourite restaurant or try a new one?

The solution used here is called **epsilon-greedy** (`QTable::epsilon_greedy_action()`):

- with probability **ε** (epsilon) pick a **random** move,
- otherwise pick the move with the **highest Q value**.

ε starts at 1 (100% random) and is multiplied by 0.995 after every episode. After 500 episodes it is about 8%, after
~900 it stops at 1%. On screen this is `exploration`. At first the paddle shakes chaotically, then it moves under the
ball with more and more confidence.

## Step 3: learning, or the Bellman equation

This is the heart of the whole algorithm. After every step the agent knows:

- the state it was in (**s**),
- the move it made (**a**),
- the reward it got (**r**),
- the state it ended up in (**s'**).

And it corrects one number in the table (`QTable::update()`):

```
target    = r + γ · (the highest Q value in the new state s')
Q(s, a)  ←  Q(s, a) + α · (target − Q(s, a))
```

In words: _"move a in situation s is worth the reward it gave right away, plus whatever can be collected later from
the place it led me to"_. And because a single experience may be luck, we do not overwrite the old value, we only
**move it a little towards the target**.

Two parameters:

- **α (alpha), learning rate = 0.2.** How much of the difference is corrected at once. α = 1 means "trust only the
  latest experience", α = 0 means "learn nothing". 0.2 is a compromise between speed and robustness to luck.
- **γ (gamma), discount = 0.99.** How much a reward one step later is worth. A reward 100 steps away is worth
  0.99¹⁰⁰ ≈ 0.37 of an immediate one. Thanks to that the agent prefers hitting the ball sooner rather than later and
  the sum does not grow forever. But 0.99 is high enough to see ~100 steps ahead, which is about how long the ball
  flies.

If the episode ended (the ball was missed), there is nothing "later", so the target is just r.

### An example with numbers: how the reward "travels backwards"

Take three consecutive situations just before a hit: **A → B → C**, and in C the paddle hits the ball (reward +1).
At the start the table is all zeros. For clarity, ignore the small distance penalty.

**The first ball in which the agent happens to play A → B → C → hit:**

- Step A→B: reward 0, best Q in B = 0. Target = 0. Q(A) stays 0.
- Step B→C: reward 0, best Q in C = 0. Target = 0. Q(B) stays 0.
- Step C→hit: reward **+1**. Target = 1 + 0.99 · 0 = 1. Q(C) = 0 + 0.2 · (1 − 0) = **0.2**.

The agent learned only one thing: _the move in situation C was good_.

**The second such ball:**

- Step A→B: target = 0. Q(A) = 0.
- Step B→C: the best Q in C is already 0.2! Target = 0 + 0.99 · 0.2 = 0.198. Q(B) = 0 + 0.2 · 0.198 ≈ **0.04**.
- Step C→hit: target = 1. Q(C) = 0.2 + 0.2 · (1 − 0.2) = **0.36**.

**The third such ball:** Q(A) ≈ 0.008, Q(B) ≈ 0.10, Q(C) ≈ 0.49.

You can see how the information "there is a reward here" **spreads backwards** through the situations, one step
further with every ball. After thousands of balls it reaches the moment of the serve. Then already while the ball is
high, the table shows that moving towards it is worth more than moving away. This is exactly the solution to the
[delayed reward problem](1-basics.md#the-delayed-reward-problem).

The -1 penalty works the same way: situations that lead to a miss get lower and lower values, and the agent starts
avoiding them.

## Reward shaping: a hint in the reward

With only +1 and -1 the agent learns too, but slowly, because for the ~100 steps of the ball's flight it gets **no**
information at all. So while the ball is falling, the agent gets a tiny penalty every step, proportional to the distance
between the paddle and the ball (`distance_penalty = 0.01`, so at most about -0.01 per step). It is like "warmer,
colder" in a hide-and-seek game.

The penalty is **a hundred times smaller** than for missing the ball, so it does not change what really matters. It
only speeds learning up. In tests, with the same training time (about 500 minutes of play), the average number of hits
went up from about 5-10 to about 35.

Beware, it is a double-edged sword: a hint that is too strong can teach the agent something other than what we wanted
(e.g. "stay under the ball" instead of "hit it"). Here both goals are almost the same, so it is safe.

## Why it works at all

Mathematicians proved (C. Watkins, P. Dayan, 1992) that Q-learning **always** finds the best policy if:

1. every (situation, move) pair is tried often enough (that is what exploration is for),
2. the learning rate α decreases appropriately over time,
3. the state fully describes the world (all needed information is in the state).

In practice (and in this project) points 2 and 3 hold only approximately: α is constant and the bins lose detail. That
is why the agent plays very well but not perfectly: sometimes it misses a very fast, steep ball, because two different
situations fell into the same bin.

## What the screen shows in Q-learning mode

| Label | Meaning |
| --- | --- |
| `episode` | How many balls (episodes) the agent has played. |
| `hits now, best` | Hits in the current episode and the record. An episode is cut at 50 hits. |
| `avg hits (last 100)` | Average hits over the last 100 episodes: the main measure of progress. |
| `exploration` | The current ε, i.e. what percentage of moves is random. |
| `states seen` | What percentage of the 6912 situations the agent has seen at least once. It will not reach 100%, because some situations are impossible in this game. |
| chart | `avg hits` recorded every 10 episodes. Typical shape: flat near zero, then a steep rise and a plateau. |

## Limitations, or what comes next

The table works because the description of the situation is small. Adding the ball speed (say 5 bins) and the
opponent's position (12 bins) would make the table 60 times larger. And if the state were the whole screen image, as in
Atari games, the number of possible situations would exceed the number of atoms in the universe. This is called the
**curse of dimensionality**.

The solution: instead of a table, use a **neural network** that _estimates_ the Q values for any situation, sensibly
even for situations it has never seen. That is how **DQN** (_Deep Q-Network_, DeepMind 2013) was born, which started
the modern wave of RL. The learning rule stays the same, only the "cheat sheet" changes.

---

[← Basics](1-basics.md) · [README](../README.md) · [Next: neuroevolution →](3-neuroevolution.md)
