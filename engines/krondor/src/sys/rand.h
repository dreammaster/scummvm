/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef BAK_RAND_H
#define BAK_RAND_H

namespace Krondor {
namespace Src {

/**
 * @file    RAND.H
 * @brief   Public interface to the game's pseudo-random number generator.
 * @details Declares the house PRNG (@ref game_rand, its reseed hook
 *          @ref _rand_reset_indices) and the roll macros (@ref RND, @ref RND2,
 *          @ref RNDR) layered on top of it. Every caller that includes this
 *          header gets the game generator in place of the C runtime's.
 */

/**
 * @brief Roll in [0, @p n - 1] from a masked draw.
 * @details Takes the low 12 bits of a @ref game_rand draw (@c game_rand() & 0xfff), then
 *          reduces modulo @p n.
 * @param n Exclusive upper bound; must be > 0.
 */
#define RND(n) ((unsigned)(game_rand() & 0xfff) % (n))
/**
 * @brief Cheap roll in [0, @p n - 1] with no 12-bit mask.
 * @details Reduces a full @ref game_rand draw modulo @p n. When @p n is a power of
 *          two the modulo folds to a single AND.
 * @param n Exclusive upper bound; must be > 0.
 */
#define RND2(n) ((unsigned)game_rand() % (n))
/**
 * @brief Roll in [@p lo, @p hi] inclusive.
 * @details Built on the masked 12-bit @ref game_rand draw (see @ref RND).
 * @param lo Inclusive lower bound.
 * @param hi Inclusive upper bound; must be >= @p lo.
 */
#define RNDR(lo, hi) ((lo) + (unsigned)(game_rand() & 0xfff) % ((hi) - (lo) + 1))

/**
 * @brief   The game's core pseudo-random generator.
 * @details A subtractive lagged-Fibonacci PRNG that deliberately shadows the C
 *          runtime's @c rand, so every includer draws from the game generator.
 * @return  The next pseudo-random word.
 */
extern int game_rand(void);
/**
 * @brief   Reseed the generator's two ring cursors to their starting offsets.
 * @details Restarts the walk over the state ring without altering the ring
 *          contents. Called once at boot.
 */
extern void _rand_reset_indices(void);

} // namespace Src
} // namespace Krondor

#endif
