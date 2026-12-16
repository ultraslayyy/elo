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

#ifndef ELO_LIBRARY_H
#define ELO_LIBRARY_H

#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
#ifdef ELO_BUILD
#define ELO_API __declspec(dllexport)
#else
#define ELO_API __declspec(dllimport)
#endif
#else
#define ELO_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    double  rating;
    double  rd;           // rating deviation
    double  volatility;   // degree of expected fluctuation; see paper for more
    int64_t last_updated; // time of last elo update (seconds)
} elo_t;

typedef struct {
    const elo_t *opponent;
    double score; // 0.0, 0.5, or 1.0
} elo_game_t;

typedef enum {
    ELO_P1_LOSS = -1,
    ELO_DRAW = 0,
    ELO_P1_WIN = 1
} elo_result_t;

/**
 * Default elo object for new players. Contains a default rating, RD, and volatility.
 */
ELO_API elo_t elo_default(void);

/**
 * Calculate the number of rating periods elapsed since last rating update.
 */
ELO_API double elapsed_periods(int64_t now, int64_t last_update);

/**
 * Calculate one or more games together in a rating period.
 * Opponent ratings must be a snapshot from the beginning of the rating period.
 * 
 * elapsed_periods:
 * - 1.0 = one rating period
 * - 0.5 = half a rating period
 * - 0.0 = no elapsed time
 */
ELO_API int glicko2_update_period(elo_t *player, const elo_game_t *games, size_t game_count, double elapsed_periods);

/**
 * Calculate the elo result for two players after a single game.
 */
ELO_API int calculate_elo(elo_t *p1, elo_t *p2, elo_result_t result, double p1_elapsed, double p2_elapsed);

ELO_API void   elo_set_default_rating    (double rating);
ELO_API double elo_get_default_rating    (void);
ELO_API void   elo_set_default_rd        (double rd);
ELO_API double elo_get_default_rd        (void);
ELO_API void   elo_set_default_volatility(double volatility);
ELO_API double elo_get_default_volatility(void);

#ifdef __cplusplus
}
#endif

#endif // ELO_LIBRARY_H