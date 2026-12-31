# Connect for ArcaOS and OS/2 (Qt 6)

Join the dots of the same colour with paths that fill the whole board. 20 levels and a solver.

* Original: https://github.com/huzecong/Connect, version 1.0.
* Licence: MIT (COPYING).
* **Alt+Enter** switches between full screen and window, **Ctrl+X** quits.
* Needs the `qt6-qtbase`, `qt6-qtbase-gui`, `qt6-qtmultimedia` and `libcx` packages.
* Build on ArcaOS with `compile.cmd` (needs `gcc-c++`, `make`, `qt6-qtbase-devel`, `qt6-qtmultimedia-devel`).
* Tried only in an ArcaOS virtual machine.

---

# Connect

This repository holds Connect, a game implemented in Qt where you need to connect matching colored dots with pipes to fill the entire grid without intersecting or overlapping.

The code is the product of a summer semester course project.

This project uses [qml-material](https://github.com/papyros/qml-material), the Material Design UI for Qt QML by @papyros.

# Description

You can get a glimpse of the game's mechanics through the GIF below:

![intro-1](https://raw.githubusercontent.com/huzecong/FlowFree/master/doc/image/intro-1.gif)

The game also features an auto-solve function, implementing a fast solving algorithm. You can see it in action below:

![intro-2](https://raw.githubusercontent.com/huzecong/FlowFree/master/doc/image/intro-2.gif)

The algorithm is a simple extension of what is known as "connectedness-based state compression dynamic programming" (abbreviated "plug-DP") in the Chinese community of Olympiad in Informatics contestants. It is the algorithm behind the solution to this problem: [URAL 1519 - Formula 1](http://acm.timus.ru/problem.aspx?space=1&num=1519).
A [keynote slide](https://github.com/huzecong/FlowFree/blob/master/solver/FlowFree%E6%B1%82%E8%A7%A3%E7%AE%97%E6%B3%95.key) in Chinese briefly describes the algorithm.
