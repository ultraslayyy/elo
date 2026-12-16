# Elo Unity bindings documentation

Elo currently has bindings for a unity package that anyone can install. This makes adding basic rating systems to unity games easier, as the original implementation is in C.

> [!NOTE]
> Supports unity versions `2022.3.xf1` and higher.

## Installation

There are currently two main methods of installation.

---

### Git URL

Using the Unity Package Manager (UPM) with a git URL is the easiest way to install and use the package.

Inside your unity project, go to 

`Window -> Package Manager -> + -> Add package from git URL`

and use the url
`https://github.com/ultraslayyy/elo.git?path=/bindings/unity`.

You may also use a specific version, but only once tags are setup up fully. For more specific usage, see the [Unity documentation on git URLs](https://docs.unity.com/en-us/engine/7000.0/manual/packages-list/upm-git-dependencies/upm-git#extended-syntax) (or the older [manual](https://docs.unity3d.com/2022.3/Documentation/Manual/upm-git.html#extended)). An example would be `https://github.com/ultraslayyy/elo.git#v1.0.0?path=/bindings/unity`.

<details>
<summary>Manually</summary>

> Alternatively to using UPM, you can manually add
> ```json
> {
>   "dependencies": {
>     "com.ultra.elo": "https://github.com/ultraslayyy/elo.git?path=/bindings/unity"
>   }
> }
> ```
> 
> to your project's `Packages/manifest.json`.

</details>

---

### Local Package

You can also use a local package instead.

First, clone the repository into some place where you want the package to live, for example:
```sh
git clone https://github.com/ultraslayyy/elo
# clones into ./elo
```

Inside your unity project, you can then go to the UPM:

`Window -> Package Manager -> + -> Add package from disk`,

and select the location of the `package.json`, in our case

`parent/elo/bindings/unity/package.json`.

<details>
<summary>Manually</summary>

> Alternatively to using UPM, you can manually add
> ```json
> {
>   "dependencies": {
>     "com.ultra.elo": "path/to/bindings/unity"
>   }
> }
> ```
> 
> to your project's `Packages/manifest.json`.

</details>

## Usage

The public-facing source files have numerous explanative (or explanatory) comments that appear on-hover in many code editors. However they still are documented here, or can be seen—albeit in less detail—in [`bindings/unity/Runtime/Elo.cs`](../bindings/unity/Runtime/Elo.cs).

The package is contained within the `Ultra.Elo` namespace. Hence, when using `using Ultra.Elo;` you can strip `Ultra.Elo` off these component references.

### `Ultra.Elo.EloResult`

```cs
public enum EloResult
{
    P1Loss = -1,
    Draw = 0,
    P1Win = 1
}
```

This is a basic enum used for the `Elo.Calculate` function documented later. This may get confusingly used in the `Score` field of `EloGame`, however these same values are not valid there.

### `Ultra.Elo.EloGame`

```cs
public struct EloGame(Elo opponent, double score)
{
    public Elo Opponent = opponent;
    public double Score = score;
}
```

This is a standard structure that stores the elo portion of a match result. This is used solely for the `Elo.UpdatePeriod` function, in the input for multiple games.

Here, `Score` can be one of: `1`, `0.5`, or `0`; meaning a win, draw, or loss (to opponent) respectively.

### `Ultra.Elo.EloConfig`

```cs
public static class EloConfig
{
    public static double DefaultRating     { get; set; };
    public static double DefaultRd         { get; set; };
    public static double DefaultVolatility { get; set; };
}
```

This is a basic static configuration class. The reason it is static as of now is the lack of instantiation required, as the get and set functions of each update the variable in the core shared library that underpins this wrapper.

Rd here means rating deviation. For more info on what this and volatily do exactly, refer to the [Glicko-2 paper](https://www.glicko.net/glicko/glicko2.pdf).

The standard default values here are as follows:
| Field            | Default | Typical default |
| ---------------- | ------- | ----------------|
| Rating           | 600     | 1500            |
| Rating deviation | 100     | 350             |
| Volatility       | 0.06    | 0.06 (unknown)  |

### `Ultra.Elo.Elo`

```cs
public struct Elo
{
    public double Rating;
    public double Rd;
    public double Volatility;
    public long LastUpdated;

    // functions documented individually below
}
```

This is the basic elo object used to instantiate players. Here `Rd` (rating deviation) and `Volatility` refer to internal values used to calculate elo changes; making them public rather than private has no particular downsides. `LastUpdated` is not updated automatically currently. In future it may be, but for the time being it is not.

### `Ultra.Elo.Elo.Default`

```cs
public struct Elo
{
    public static Elo Default();
}
```

Returns the default elo object filled with a default rating, rating deviation, and volatility; it also does not update the time of last update as of yet. The defaults are influenced by the values set in `EloConfig`.

<details>
<summary>Example file</summary>

> ```cs
> using Ultra.Elo;
>
> public class Example
> {
>     void Test()
>     {
>         Elo alice = Elo.Default();
>         Elo bob = Elo.Default();
>     }
> }
> ```

</details>

### `Ultra.Elo.Elo.ElapsedPeriods`

```cs
public struct Elo
{
    public static double ElapsedPeriods(long now, long lastUpdate);
}
```

Returns a fractional number of rating periods since the last update of a player's elo. The current rating period is 24 hours, and is—for the mean time—unconfigurable.

<details>
<summary>Example file</summary>

> ```cs
> using System;
> using Ultra.Elo;
> 
> public class Example
> {
>     void Test()
>     {
>         Elo alice = Elo.Default();
>         alice.LastUpdated = DateTimeOffset.UtcNow.ToUnixTimeSeconds();
>         
>         // +1 default time period; 24 hours
>         long now = alice.LastUpdated + 86400;
>         
>         long periods = Elo.ElapsedPeriods(now, alice.LastUpdated); // 1
>     }
> }
> ```

</details>

### `Ultra.Elo.Elo.Calculate`

```cs
public struct Elo
{
    public static int Calculate(ref Elo p1, ref Elo p2, EloResult result, double p1Elapsed, double p2Elapsed);
}
```

Calculates and sets the rating of both players depending on who won, and how long it has been since each player's elo has been updated. The parameters are fairly self explanatory, and need not much explanation.

<details>
<summary>Example file</summary>

> ```cs
> using Ultra.Elo;
> 
> public class Example
> {
>     void Test()
>     {
>         Elo alice = Elo.Default();
>         Elo bob = Elo.Default();
> 
>         // alice wins, exactly 24 hours since either has played
>         Elo.Calculate(ref alice, ref bob, EloResult.P1Win, 1.0, 1.0);
> 
>         // alice.rating: 600 -> 625.76 (2 d.p.)
>         // bob.rating:   600 -> 574.24 (2 d.p.)
>         // The fact that Alice went up as much as bob went down is coincidence since both their deviations and volatility are exactly equal.
>     }
> }
> ```

</details>

### `Ultra.Elo.Elo.UpdatePeriod`

```cs
public struct Elo
{
    public static int UpdatePeriod(ref Elo player, EloGame[] games, double elapsedPeriods);
}
```

Calculates the sets the rating of a single player depending on their matches played. The ratings of their opponents (in `EloGame`) must be a snapshot from the beginning of the rating period. `elapsedPeriods` is the number of rating periods that have elapsed between the first and last match, and can be easily calculated with `Elo.ElapsedPeriods`.

This can give more accurate results than single game updates, however offer less opportunities for use in most cases.

<details>
<summary>Example file</summary>

> ```cs
> using Ultra.Elo;
> 
> public class Example
> {
>     // Test from tests/test.c, or from the bottom of the Glicko-2 paper
>     void Test()
>     {
>         Elo alice   = { 1500.0, 200.0, EloConfig.DefaultVolatility };
>         Elo bob     = { 1400.0, 30.0,  EloConfig.DefaultVolatility };
>         Elo charlie = { 1550.0, 100.0, EloConfig.DefaultVolatility };
>         Elo david   = { 1700.0, 300.0, EloConfig.DefaultVolatility };
> 
>         Elo alicePre = alice;
>         Elo bobPre = bob;
>         Elo charliePre = charlie;
>         Elo davidPre = david;
> 
>         EloGame[] aliceGames = new EloGame[]
>         {
>             { bobPre,     1 }, // win
>             { charliePre, 0 }, // loss
>             { devidPre,   0}   // loss
>         };
> 
>         // All 3 games over 24 hours
>         Elo.UpdatePeriod(ref alice, aliceGames, 1.0);
> 
>         // alice.rating: 1500 -> 1464.05-06 (2 d.p.)
>         // alice.rd:     200  -> 151.52     (2 d.p.)
>         // alice.volatility: 0.06 -> 0.059996
>     }
> }
> ```

</details>