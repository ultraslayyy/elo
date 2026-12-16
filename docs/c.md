# Elo C documentation

Elo is originally coded in C, so expect the smoothest experience through using the C version either in its shared library or simple vendored build form.

## Installation

Installation is fairly simple, though I won't go over many of the details as every C project is set up a little differently.

The first and easiest way is to drag and drop the `src/elo.c` and `include/elo.h` into your C project, for example into a `vendor/elo` folder (common structure idiom), and then include in the build process.

The other way is to use the shared library. Instead, you obtain the `dll` or `so` file (either from the releases page or from a bindings subfolder), and include that somehow in the build process; and rather than using `include/elo.h`, you use `include/elo_library.h`.

You may ask, why two different near-identical headers? My honest answer to that, is that `elo.h` is a nice and clean header that I can use to show off, and `elo_library.h` has all the `ELO_API` stuff that makes the header as a whole look less clean. Not only that, but the library header exports a few more functions that the standalone C header does not, currently only being the setter and getter functions for default values; as in a non-shared library approach those are not needed and only clog up the symbol table.

## Usage

The public-facing files have—in my opinion—adequate documentation in it of itself. As a consequence, this section doesn't document each individual functions like other bindings may, since the header already does the same thing, rather this will contain example files for the major functions. The main header in question is [`include/elo.h`](../include/elo.h), or for the library header, [`include/elo_library.h`](../include/elo_library.h).

<details>
<summary>Example usage of <code>calculate_elo</code></summary>

> ```c
> #include <elo/elo.h>
> 
> int example() {
>     elo_t alice = elo_default();
>     elo_t bob   = elo_default();
> 
>     // Alice wins, exactly 24 hours since either has played
>     calculate_elo(&alice, &bob, ELO_P1_WIN, 1.0, 1.0);
> 
>     // alice.rating: 600 -> 625.76 (2 d.p.)
>     // bob.rating:   600 -> 574.24 (2 d.p.)
>     // Alice increasing as much as bob decreased is a coincidence due to them both have identical rd and volatility
> }
> ```

</details>

<details>
<summary>Example usage of <code>glicko2_update_period</code></summary>

> See [`tests/test.c`](../tests/test.c).

</details>