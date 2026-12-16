/**
 * Copyright 2026 ultraslayyy
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifdef ELO_LIBRARY
#include "elo_library.h"
#else
#include "elo.h"
#endif

#include <float.h>
#include <math.h>

/**
 * Uses the Glicko-2 system
 * https://www.glicko.net/glicko/glicko2.pdf
 * 
 * Most variable names take after the paper, and can therefore be cross-referenced easily. For instance,
 * - sigma = volatility
 * - mu = new Glick-2 rating
 * - phi = rating deviation
 * - epsilon = convergence tolerance
 * 
 * Instead of using a flat and constant period, I use a fractional period (fractional to the predefined period ELO_PERIOD_SECONDS).
 */

double ELO_DEFAULT_RATING     = 600.0; // typically 1500
double ELO_DEFAULT_RD         = 100.0; // typically 350
double ELO_DEFAULT_VOLATILITY = 0.06 ;

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define ELO_SCALE   173.7178 // conversion ratio to a conventional scale
#define ELO_TAU     0.5      // 0.75 on lichess, controls volatility changes
#define ELO_EPSILON 1e-6     // convergence tolerance for volatility solver

#define ELO_PERIOD_SECONDS 86400.0 // rating period (seconds)

/**
 * Opponent weighting
 * Corresponds to the g(phi) function from the paper
 */
static double glicko_g(double phi) {
    return 1.0 / sqrt(1.0 + (3.0 * phi * phi) / (M_PI * M_PI));
}

/**
 * Expected score.
 * Corresponds to the E(mu,mu_j,phi_j) function from the paper (j meaning opponent).
 */
static double glicko_E(double mu, double opp_mu, double opp_phi) {
    double g = glicko_g(opp_phi);
    return 1.0 / (1.0 + exp(-g * (mu - opp_mu)));
}

// Corresponds to the f(x) volatility function from the paper
static double volatility_f(double x, double delta, double phi, double v, double a, double tau) {
    double ex = exp(x);

    double numerator   = ex * (delta * delta - phi * phi - v - ex);
    double denominator = 2.0 * pow(phi * phi + v + ex, 2);

    return numerator / denominator - (x - a)/(tau * tau);
}

// Calculate new volatility
static double update_volatility(double phi, double sigma, double delta, double v, double tau) {
    double a = log(sigma * sigma);

    double A = a;
    double B;

    if (delta * delta > phi * phi + v) {
        B = log(delta * delta - phi * phi - v);
    } else {
        int k = 1;

        while (volatility_f(a - k * tau, delta, phi, v, a, tau) < 0.0) {
            ++k;
        }

        B = a - k * tau;
    }

    double fA = volatility_f(A, delta, phi, v, a, tau);
    double fB = volatility_f(B, delta, phi, v, a, tau);

    while (fabs(B - A) > ELO_EPSILON) {
        double C  = A + (A - B) * fA / (fB - fA);
        double fC = volatility_f(C, delta, phi, v, a, tau);

        if (fC * fB < 0.0) {
            A = B;
            fA = fB;
        } else {
            fA /= 2.0;
        }

        B = C;
        fB = fC;
    }

    return exp(A / 2.0);
}

static int valid_elo(const elo_t *p) {
    return p && isfinite(p->rating) && isfinite(p->rd) && isfinite(p->volatility) && p->rd > 0.0 && p->volatility > 0.0;
}

int glicko2_update_period(elo_t *player, const elo_game_t *games, size_t game_count, double elapsed_periods) {
    if (!valid_elo(player) || (!games && game_count != 0) || !isfinite(elapsed_periods) || elapsed_periods < 0.0) {
        return -1;
    }

    double mu    = (player->rating - ELO_DEFAULT_RATING) / ELO_SCALE;
    double phi   = player->rd / ELO_SCALE;
    double sigma = player->volatility;

    if (game_count == 0) {
        // Just re-calculate rating deviation
        double phi_new = sqrt(phi * phi + elapsed_periods * sigma * sigma);

        if (!isfinite(phi_new)) {
            return -1;
        }

        player->rd = ELO_SCALE * phi_new;
    }

    double variance_sum    = 0.0;
    double improvement_sum = 0.0;

    for (size_t i = 0; i < game_count; ++i) {
        const elo_game_t *game = &games[i];

        if (!valid_elo(game->opponent) || !isfinite(game->score) || game->score < 0.0 || game->score > 1.0) {
            return -1;
        }

        const elo_t *opp = game->opponent;

        double opp_mu = (opp->rating - ELO_DEFAULT_RATING) / ELO_SCALE;
        double opp_phi = opp->rd / ELO_SCALE;
        double g = glicko_g(opp_phi);
        double E = glicko_E(mu, opp_mu, opp_phi);
        double contribution = g * (game->score - E);

        variance_sum += g * g * E * (1.0 - E);
        improvement_sum += contribution;
    }

    if (!isfinite(variance_sum) || !isfinite(improvement_sum) || variance_sum <= 0.0) {
        return -1;
    }

    double v     = 1.0 / variance_sum;
    double delta = v * improvement_sum;

    double sigma_new = update_volatility(phi, sigma, delta, v, ELO_TAU);

    if (!isfinite(sigma_new) || sigma_new <= 0.0) {
        return -1;
    }

    double phi_star   = sqrt(phi * phi + elapsed_periods * sigma_new * sigma_new);
    double phi_new    = 1.0 / sqrt(1.0 / (phi_star * phi_star) + 1.0 / v);
    double mu_new     = mu + phi_new * phi_new * improvement_sum;
    double rating_new = ELO_DEFAULT_RATING + ELO_SCALE * mu_new;
    double rd_new     = ELO_SCALE * phi_new;

    if (!isfinite(rating_new) || !isfinite(rd_new) || !isfinite(sigma_new) || rd_new <= 0.0) {
        return -1;
    }

    player->rating     = rating_new;
    player->rd         = rd_new;
    player->volatility = sigma_new;

    return 0;
}

// Increase RD due to inactivity
static int age_rating(elo_t *rating, double elapsed_periods) {
    if (!valid_elo(rating) || !isfinite(elapsed_periods) || elapsed_periods < 0.0) {
        return -1;
    }

    double phi   = rating->rd / ELO_SCALE;
    double sigma = rating->volatility;
    
    double phi_new = sqrt(phi * phi + elapsed_periods * sigma * sigma);
    if (!isfinite(phi_new)) {
        return -1;
    }

    rating->rd = ELO_SCALE * phi_new;

    return 0;
}

int calculate_elo(elo_t *p1, elo_t *p2, elo_result_t result, double p1_elapsed, double p2_elapsed) {
    if (!valid_elo(p1) || !valid_elo(p2) || p1 == p2) {
        return -1;
    }

    double score1;

    switch (result) {
        case ELO_P1_WIN:
            score1 = 1.0;
            break;
        case ELO_DRAW:
            score1 = 0.5;
            break;
        case ELO_P1_LOSS:
            score1 = 0.0;
            break;
        default:
            return -1;
    }

    elo_t old_p1 = *p1;
    elo_t old_p2 = *p2;

    elo_t aged_p1 = old_p1;
    elo_t aged_p2 = old_p2;

    if (age_rating(&aged_p1, p1_elapsed) != 0 || age_rating(&aged_p2, p2_elapsed) != 0) {
        return -1;
    }

    elo_game_t game1 = {
        .opponent = &aged_p2,
        .score = score1
    };

    elo_game_t game2 = {
        .opponent = &aged_p1,
        .score = 1.0 - score1
    };

    if (glicko2_update_period(p1, &game1, 1, p1_elapsed) != 0) {
        return -1;
    }

    if (glicko2_update_period(p2, &game2, 1, p2_elapsed) != 0) {
        *p1 = old_p1;
        *p2 = old_p2;
        return -1;
    }

    return 0;
}

double elapsed_periods(int64_t now, int64_t last_update) {
    if (now <= last_update) {
        return 0.0;
    }

    return (double)(now - last_update) / ELO_PERIOD_SECONDS;
}

elo_t elo_default(void) {
    return (elo_t){
        .rating = ELO_DEFAULT_RATING,
        .rd = ELO_DEFAULT_RD,
        .volatility = ELO_DEFAULT_VOLATILITY
    };
}

/**
 * Shared library specific functions.
 * Declarations found in include/elo_library.h
 */

void elo_set_default_rating(double rating) {
    ELO_DEFAULT_RATING = rating;
}

double elo_get_default_rating(void) {
    return ELO_DEFAULT_RATING;
}

void elo_set_default_rd(double rd) {
    ELO_DEFAULT_RD = rd;
}

double elo_get_default_rd(void) {
    return ELO_DEFAULT_RD;
}

void elo_set_default_volatility(double volatility) {
    ELO_DEFAULT_VOLATILITY = volatility;
}

double elo_get_default_volatility(void) {
    return ELO_DEFAULT_VOLATILITY;
}