# ai

Programs that learn by trying, with nothing in their code that says how to do the task.

| Directory | What it is |
| --- | --- |
| [`ai_pong`](ai_pong) | A Pong paddle that teaches itself to play, by Q-learning or by neuroevolution, switched on the fly. Once it has learned, you can play against it. With the learning explained step by step for a reader who has never dealt with machine learning, in English and in Polish |
| [`ai_common`](ai_common) | The learning itself, with nothing about Pong in it: a Q table with its update rule, a small neural network, and the step from one generation of networks to the next (selection, elitism, mutation) |
| [`_tests_`](_tests_) | Tests of `ai_common`, and that both methods really learn to hit the ball |

The program runs in the browser at <https://marekkijo.github.io/demos/#/ai_pong>. How to build it, its controls and
the explanations are in [`ai_pong/README.md`](ai_pong/README.md).
