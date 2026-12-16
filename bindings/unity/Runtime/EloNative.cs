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
    internal static class EloNative
    {
        private const string Library = "libelo";

        [StructLayout(LayoutKind.Sequential)]
        internal struct NativeEloGame
        {
            public IntPtr Opponent;
            public double Score;
        }

        [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
        internal static extern Elo elo_default();

        [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
        internal static extern double elapsed_periods(long now, long lastUpdate);

        [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
        internal static extern int glicko2_update_period(
            ref Elo player,
            [In] NativeEloGame[] games,
            UIntPtr gameCount,
            double elapsedPeriods
        );

        [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
        internal static extern int calculate_elo(
            ref Elo p1,
            ref Elo p2,
            EloResult result,
            double p1Elapsed,
            double p2Elapsed
        );

        [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
        internal static extern void elo_set_default_rating(double rating);

        [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
        internal static extern double elo_get_default_rating();

        [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
        internal static extern void elo_set_default_rd(double rd);

        [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
        internal static extern double elo_get_default_rd();

        [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
        internal static extern void elo_set_default_volatility(double volatility);

        [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
        internal static extern double elo_get_default_volatility();
    }
}