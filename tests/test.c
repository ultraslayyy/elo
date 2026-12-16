#include "elo.h"
#include <stdio.h>

int main() {
    elo_t alice = {
        .rating = 1500.0,
        .rd = 200.0,
        .volatility = ELO_DEFAULT_VOLATILITY
    };
    elo_t bob = {
        .rating = 1400.0,
        .rd = 30.0,
        .volatility = ELO_DEFAULT_VOLATILITY
    };
    elo_t charlie = {
        .rating = 1550.0,
        .rd = 100.0,
        .volatility = ELO_DEFAULT_VOLATILITY
    };
    elo_t david = {
        .rating = 1700,
        .rd = 300.0,
        .volatility = ELO_DEFAULT_VOLATILITY
    };

    // store all for calculations
    elo_t alice_before   = alice;
    elo_t bob_before     = bob;
    elo_t charlie_before = charlie;
    elo_t david_before   = david;

    elo_game_t alice_games[] = {
        { &bob_before,     1 },
        { &charlie_before, 0 },
        { &david_before,   0 }
    };

    // Over the span of one rating period
    int result = glicko2_update_period(&alice, alice_games, 3, 1.0);

    /**
     * Expected:
     * - Rating = 1464.05-06
     * - RD = 151.52
     * - Volatility = 0.059996
     */

    printf("Return code: %d\nRating: %f -> %f\nRD: %f -> %.2f\nVolatility: %f -> %f",
        result, alice_before.rating, alice.rating, alice_before.rd, alice.rd,
        alice_before.volatility, alice.volatility);
}