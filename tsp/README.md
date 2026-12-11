# TSP

The travelling salesman problem solved by an artificial neural network, which I wrote as a student, sometime between
2006 and 2009. Only [a video](https://www.youtube.com/watch?v=L7lmUd2WyWg) is left, so this is a rebuild.

The network is a self-organizing map of Kohonen: a ring of neurons. Every iteration one random city pulls the neuron
nearest to it, the winner, towards itself, and with it the neurons next to the winner along the ring, less the farther
they are (a gaussian of the distance on the ring). The pull and the reach of the neighbourhood shrink as it learns, so
the ring first takes the rough shape of the cities and then settles through every one of them. Reading the cities in
the order of their winners along the ring gives the tour.

- **Cities**: random, clusters, a circle, a grid or letters; new ones on a click, or added one by one by clicking, and
  dragged to a new place while the network learns.
- **The network**, changed live: neurons per city, the learning rate, the neighbourhood at the start and the half-lives
  of both, iterations per frame; pause and single iterations.
- **The winner**: for the city under the pointer (or the last one when stepping) the winner and the neighbours it
  pulls, brighter the stronger the pull.
- **A comparison**: nearest neighbour followed by 2-opt (reversing a stretch of the tour while that shortens it), with
  both lengths and the difference in percent, and a chart of the length of the network's tour over time.
- **A sphere**: the same on a globe, distances along great circles.
- **Effects**, in a panel of their own (P switches between the network and the effects): trails of the ring, its
  neurons or all that moves, fading through a ramp of colours (blue, violet, orange to black; fire; ice; neon; or their
  own colours), which stay on the plane or the turning sphere; normal, additive, screen or lighten blending; colours of
  the ring by its order or by how fast each neuron moves; the width of the lines and the sizes of the neurons and the
  cities; a glow; flashes of the cities as they pull; backgrounds; a solid globe and the density of its grid; and a few
  looks that set all of these at once.
