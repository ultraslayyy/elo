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

using System;
using System.Runtime.InteropServices;

namespace Ultra.Elo
{
    /// <summary>
    /// Not used for games inputted to Elo.UpdatePeriod, only Elo.Calculate
    /// </summary>
    public enum EloResult
    {
        P1Loss = -1,
        Draw = 0,
        P1Win = 1
    }

    /// <summary>
    /// Basic ELO object
    /// </summary>
    [StructLayout(LayoutKind.Sequential)]
    public struct Elo
    {
        public double Rating;

        /// <summary>
        /// Rating deviation
        /// </summary>
        public double Rd;
        public double Volatility;
        public long LastUpdated;

        /// <returns>Default elo object</returns>
        public static Elo Default()
        {
            return EloNative.elo_default();
        }

        /// <summary>
        /// Calculate the number of rating periods elapsed since last rating update
        /// </summary>
        /// <param name="now">Current time</param>
        /// <param name="lastUpdate">Time of last update</param>
        /// <returns>Number of elapsed periods</returns>
        public static double ElapsedPeriods(long now, long lastUpdate)
        {
            return EloNative.elapsed_periods(now, lastUpdate);
        }

        /// <summary>
        /// Calculate the elo result for two players after a single game
        /// </summary>
        /// <param name="p1">Player 1</param>
        /// <param name="p2">Player 2</param>
        /// <param name="result">Match result</param>
        /// <param name="p1Elapsed">Elapsed periods for player 1</param>
        /// <param name="p2Elapsed">Elapsed periods for player 2</param>
        /// <returns>Status code, 0 = success, -1 = error</returns>
        public static int Calculate(ref Elo p1, ref Elo p2, EloResult result, double p1Elapsed, double p2Elapsed)
        {
            return EloNative.calculate_elo(ref p1, ref p2, result, p1Elapsed, p2Elapsed);
        }

        /// <summary>
        /// Calculate one or more games together in a rating period.
        /// Opponent ratings must be a snapshot from the beginning of the rating period.
        /// </summary>
        /// <param name="player">Player whose ELO to update</param>
        /// <param name="games">Games that player completed</param>
        /// <param name="elapsedPeriods">Number of periods elapsed over all games</param>
        /// <returns></returns>
        public static int UpdatePeriod(ref Elo player, EloGame[] games, double elapsedPeriods)
        {
            //ArgumentNullException.ThrowIfNull(games);
            if (games == null)
                throw new ArgumentNullException(nameof(games));

            var nativeGames = new EloNative.NativeEloGame[games.Length];
            
            var allocations = new IntPtr[games.Length];

            try
            {
                for (int i = 0; i < games.Length; i++)
                {
                    IntPtr opponent = Marshal.AllocHGlobal(Marshal.SizeOf<Elo>());

                    allocations[i] = opponent;

                    Marshal.StructureToPtr(games[i].Opponent, opponent, false);

                    nativeGames[i] = new EloNative.NativeEloGame
                    {
                        Opponent = opponent,
                        Score = games[i].Score
                    };
                }

                return EloNative.glicko2_update_period(ref player, nativeGames, new UIntPtr((uint)games.Length), elapsedPeriods);
            }
            finally
            {
                foreach (IntPtr allocation in allocations)
                {
                    if (allocation != IntPtr.Zero)
                        Marshal.FreeHGlobal(allocation);
                }
            }
        }
    }

    public static class EloConfig
    {
        /// <summary>
        /// Default rating
        /// </summary>
        public static double DefaultRating
        {
            get => EloNative.elo_get_default_rating();
            set => EloNative.elo_set_default_rating(value);
        }

        /// <summary>
        /// Default rating deviation
        /// </summary>
        public static double DefaultRd
        {
            get => EloNative.elo_get_default_rd();
            set => EloNative.elo_set_default_rd(value);
        }

        /// <summary>
        /// Default volatility
        /// </summary>
        public static double DefaultVolatility
        {
            get => EloNative.elo_get_default_volatility();
            set => EloNative.elo_set_default_volatility(value);
        }

        public static void Configure(double rating, double rd, double volatility)
        {
            DefaultRating = rating;
            DefaultRd = rd;
            DefaultVolatility = volatility;
        }
    }

    /// <summary>
    /// Standard ELO game. Used for UpdatePeriod
    /// </summary>
    /// <param name="opponent">Versed player</param>
    /// <param name="score">Match result. 1 = win, 0.5 = draw, 0 = loss (to opponent)</param>
    public struct EloGame//(Elo opponent, double score)
    {
        public Elo Opponent;// = opponent;
        public double Score;// = score;

        public EloGame(Elo opponent, double score)
        {
            Opponent = opponent;
            Score = score;
        }
    }
}