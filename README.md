*This project has been created as part of the 42 curriculum by atrombel and cgasser.*

# cub3D

A first-person 3D maze renderer written in C as part of the **42 Common Core** at 42 Lausanne.

cub3D turns a two-dimensional map into a textured, interactive 3D environment using raycasting. Inspired by the rendering techniques of early first-person games, the project explores computer graphics, geometry, memory management and event-driven programming without relying on a full-featured game engine.

## Features

- Textured walls with separate north, south, east and west textures (XPM).
- Raycasting using the Digital Differential Analyzer (DDA) algorithm.
- Perspective projection with fish-eye correction and vertical texture sampling.
- Configurable floor and ceiling colors.
- Real-time movement, rotation and wall collision detection.
- Frame-rate-independent movement using delta time.
- Validation of map structure, player spawn, texture paths and RGB values.
- Flood-fill validation of all walkable areas, including disconnected regions.
- Cleanup of allocated resources on normal exit and initialization errors.

## Build and run

The project uses **MiniLibX for Linux (X11)**, a C compiler, GNU Make and the project's Libft library.

On Debian or Ubuntu, install the basic build dependencies if needed:

```bash
sudo apt install build-essential libx11-dev libxext-dev
```

From the repository root:

```bash
make
./cub3D maps/lvl_0.cub
```

To load another level, pass its `.cub` path as the only argument.

### Makefile targets

| Command | Description |
| :--- | :--- |
| `make` | Build the executable |
| `make clean` | Remove object files |
| `make fclean` | Remove object files and the executable |
| `make re` | Rebuild the project |

## Controls

| Input | Action |
| :--- | :--- |
| `W` / `S` | Move forward / backward |
| `A` / `D` | Strafe left / right |
| Left / right arrows | Rotate the view |
| Mouse | Horizontal camera rotation |
| `Esc` or window close button | Exit |

## Map format

A `.cub` file contains six configuration identifiers followed by the map itself. Texture paths are relative to the working directory when using relative paths.

```text
NO ./texture/north.xpm
SO ./texture/south.xpm
WE ./texture/west.xpm
EA ./texture/east.xpm

F 99,91,53
C 181,176,139

111111111
100000001
100011001
1000N0001
100000001
111111111
```

Replace the example texture paths with existing XPM files.

| Identifier | Meaning |
| :--- | :--- |
| `NO`, `SO`, `WE`, `EA` | North, south, west and east wall textures |
| `F`, `C` | Floor and ceiling RGB colors (0–255 per channel) |
| `1` | Wall |
| `0` | Walkable space |
| `N`, `S`, `E`, `W` | Player spawn and initial orientation |
| Space | Void outside walkable areas |

The map must contain exactly one player spawn and all walkable areas must be enclosed by walls.

## How the renderer works

1. **Ray generation** — A ray is cast for each screen column across the player's field of view.
2. **DDA traversal** — The ray advances from one grid crossing to the next until it intersects a wall. The hit face and intersection coordinates identify the wall texture and its horizontal sampling coordinate.
3. **Projection** — The raw hit distance is corrected using the relative ray angle. The corrected distance determines the projected wall height.
4. **Texture mapping** — The screen-space wall column is mapped to texture coordinates. Its vertical sampling step is the texture height divided by the projected wall height. The unclipped wall position is preserved so that nearby walls remain correctly textured.
5. **Rendering** — The ceiling, textured wall and floor are drawn into an image buffer, which is then displayed using MiniLibX.

## Project structure

```text
cub3D/
├── includes/          # Shared structures, headers and constants
├── src/
│   ├── atrombel/      # Parsing, validation and map handling
│   ├── cgasser/       # Game engine, rendering, input and cleanup
│   └── main.c
├── libft/             # Custom C library
├── minilibx-linux/    # Graphics library
├── maps/              # .cub level files
├── texture/           # XPM wall textures
└── Makefile
```

## Testing

During development, a local regression suite passed 127 invalid-input scenarios and 23 valid-map smoke tests. These tests covered argument handling, identifiers, RGB boundaries, map closure, texture loading and window initialization. They are not an official 42 evaluation.

To inspect memory usage interactively:

```bash
valgrind --leak-check=full --show-leak-kinds=all --track-fds=yes \
    ./cub3D maps/lvl_0.cub
```

The reviewed Valgrind reports showed no definitely, indirectly or possibly lost memory. Warnings from the X11/libxcb graphics stack were observed and are distinct from a confirmed zero-error Valgrind run.

## Sources
- [Lode's Computer Graphics Tutorial — Raycasting](https://lodev.org/cgtutor/raycasting.html)
- [F. Permadi — Raycasting Tutorial](https://permadi.com/tutorials/ray-casting/)
- [Amanatides & Woo — A Fast Voxel Traversal Algorithm](https://www.eecs.yorku.ca/~amana/research/grid.pdf)
- [MiniLibX Linux](https://github.com/42paris/minilibx-linux)
- [MiniLibX Documentation](https://harm-smits.github.io/42docs/libs/minilibx)
- [Valgrind — Memcheck Documentation](https://valgrind.org/docs/manual/mc-manual.html)
- [DDA]https://www.youtube.com/watch?v=NbSee-XM7WA
- [fish_eyes]https://www.youtube.com/watch?v=gYRrGTC7GtA

## Authors

- **atrombel**
- **cgasser**

Developed as a collaborative educational project at 42 Lausanne.
