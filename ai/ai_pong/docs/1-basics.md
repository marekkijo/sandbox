# 1. Basics: agent, environment, reward

[← README](../README.md) · [Next: Q-learning →](2-q-learning.md)

## A regular program versus a program that learns

In a regular program the programmer writes the rules. If the Pong paddle were controlled "by hand", the code would
look more or less like this:

```cpp
if (ball.x < paddle.x) { move_left(); } else { move_right(); }
```

That works, but only because a **human** knew how to play and wrote that knowledge down as code.

Machine learning turns this around. The programmer does **not** write how to play. They only write:

1. what the game looks like (rules, physics),
2. what the program can do (move the paddle left, right, or stay),
3. **what is good and what is bad** (hitting the ball is good, letting it through is bad),
4. **a way** for the program to improve its behaviour based on experience.

The rest, the concrete "if the ball is here and flies there, go left", emerges by itself from thousands of attempts.
Nowhere in the learning code of this project is there a rule "move under the ball". Yet after a while the paddle does
exactly that.

## Words that will keep coming back

Reinforcement learning (RL) has its own vocabulary. It is worth learning, because the same words appear in every
article and course about RL, from Pong to robots and AlphaGo.

| Term | General meaning | In this project |
| --- | --- | --- |
| **Agent** | The one who makes decisions and learns. | The blue paddle at the bottom. |
| **Environment** | The world the agent acts in. The agent does not know its rules, it only sees the effects. | The `PongEnv` class: ball, walls, paddle, physics. |
| **State** | The description of the situation the agent gets before deciding. | Where the ball is, which way it flies, where the paddle is. |
| **Action** | What the agent can do at a given moment. | `Left`, `Stay` or `Right`. |
| **Reward** | A number saying "that was good" (positive) or "that was bad" (negative). | +1 for a hit, -1 for letting the ball through. |
| **Step** | One "tick" of the world: the agent picks an action, the world changes, the agent gets a reward. | 1/120 of a second of game time. |
| **Episode** | One "round" from start to finish. | From the serve until the ball is missed (or 50 hits). |
| **Policy** | The agent's "strategy": the recipe for which action to pick in which state. This is what we learn. | The Q table or the neural network. |

The reinforcement learning loop always looks the same:

```
        ┌─────────── state, reward ─────────────┐
        │                                       │
        ▼                                       │
   ┌─────────┐          action            ┌─────────────┐
   │  AGENT  │ ─────────────────────────▶ │ ENVIRONMENT │
   └─────────┘                            └─────────────┘
```

1. The agent looks at the **state**.
2. It picks an **action** according to its current **policy**.
3. The environment makes one **step** and returns the new state and a **reward**.
4. The agent **improves** its policy based on what happened.
5. Back to point 1. Millions of times.

In the code this is the loop in `QLearningTrainer::train()` (file `core/q_learning_trainer.cpp`). It literally has
three numbered steps in its comments.

## Why the reward matters so much

The reward is the **only** information about what we want. The agent does not understand the word "Pong" or "hit the
ball". It only understands that some situations give +1 and others -1, and it tries to collect as much as possible in
total.

That can be treacherous. If we, for example, rewarded "standing still", the agent would learn to stand still, not to
play. Designing the reward is in practice one of the hardest parts of RL. In this project it is very simple:

- **+1** when the paddle hits the ball,
- **-1** when the ball leaves the field at the bottom,
- a **small penalty** (at most about -0.01) for the paddle being far from a falling ball. This is so-called _reward
  shaping_, a "hint" that speeds learning up. The [Q-learning chapter](2-q-learning.md#reward-shaping-a-hint-in-the-reward)
  explains it in detail.

## The delayed reward problem

This is the core of the difficulty. The reward comes **late**. The paddle has to start moving in the right direction
while the ball is still high, but it only gets +1 or -1 when the ball reaches the bottom, often more than 100 steps
later. Which of those 100 moves was good and which was bad? This is called the **credit assignment problem**.

The two methods in this app solve it differently:

- **Q-learning** "pushes" the reward information backwards, step by step, from the moment of the hit to earlier and
  earlier situations. After many episodes even the situation "ball high, flying left, paddle on the right" has it
  written in the table that moving left pays off more. [Chapter 2](2-q-learning.md) shows exactly how.
- **Neuroevolution** does not look at single moves at all. It only judges **the result of the whole game** (how many
  hits) and breeds those who did best. Details are in [chapter 3](3-neuroevolution.md).

## Why Pong

- **A simple world:** one ball, walls, a paddle. All the physics is about 100 lines (`core/pong_env.cpp`).
- **Few actions:** only 3, so the agent can try all of them.
- **A clear reward:** hit or miss.
- **Progress is visible to the naked eye:** at first the paddle jerks around randomly, after a while it moves under
  the ball.
- **History:** Atari games (Pong among them) were the testing ground on which DeepMind showed in 2013-2015 that a
  single RL algorithm can learn many games from the screen image alone. That started the modern wave of RL.

## An important technical detail: the fixed time step

`PongEnv` always advances the world by exactly **1/120 of a second**, no matter how many frames per second the screen
draws. In the original version of the program the physics depended on the frame time, so the same action had different
effects on a faster and a slower computer. For learning that is deadly: the agent must be able to rely on the world
reacting **reproducibly**.

The fixed step has one more advantage: the simulation can run **faster than real time**. The _max_ button does not draw
every step, it computes hundreds of thousands of them per second, and the screen shows only the current state every
frame. An hour of play then takes a fraction of a second.

---

[← README](../README.md) · [Next: Q-learning →](2-q-learning.md)
