# Tweener

The animation library I wrote in 2010 for [RealChess](../real_chess), where it moves the pieces and the menus.

- [`tweener`](tweener) is the library, the code of 2010. A `TWEEN` changes one or more `int`, `float` or `double`
  variables from their current values to the given ones over a time, with a delay and a callback at the end, along one
  of 31 easing functions: linear, then quadratic, cubic, quartic, quintic, sine, exponential, circular, elastic, back
  and bounce, each in, out and in-out. `TWEENER::makeStep()` updates all running tweens, once per frame.
- [`tweener_demo`](tweener_demo) shows it at work. **Curves**: each easing animates a value while a linear tween
  animates the time axis, and the plot is drawn from what the library writes into the two values, frame by frame; a
  click on a curve opens it in the Point view. **Point**: a click or a tap sends a point there with the chosen easing,
  next to the same trip done linearly; a click on the curve in the corner goes back to all the curves. What a click
  would open lights up under the mouse.

```cpp
tweener::TWEENER tw;
float x = 0.0f;
tweener::TWEEN tween(500, tweener::OUT_CUBIC); // 500 ms
tween.addParam(&x, 3.5f);
tw.addTween(tween);
// every frame:
tw.makeStep();
```
