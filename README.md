# A* Search

CMPUT 201 Assignment 2.

Finds the shortest path between two points on a grid with walls in the way.

## Run

```
gcc -g -Wall -Werror -std=c99 src/assg.c -o assg
./assg < "Testcases/Final Submission Test Cases/1-1-input.txt"
```

## How it works

The grid is the smallest box that fits the start, the end and all the walls.

The open list is a min heap ordered by f, then h, then x, then y. Each step pops
the best node, adds it to the closed list and checks its 4 neighbours.

A flat array marks every square as empty, wall, open or closed, so checking one
doesn't loop through the whole closed list.

## Output

Each step prints the node, then `P` (still going), `G` (reached the end) or `F`
(no path). After `G` it prints the full path.

## Limitation

`heap_find` loops through the whole heap, so huge open grids get slower.


