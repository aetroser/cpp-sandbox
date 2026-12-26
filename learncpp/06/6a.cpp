/**
 * @file      6a.cpp
 * @brief     zgadne w 31 pytaniach
 *
 * @author    aetroser
 * @date      2026-12-26
 *
 * @copyright Copyright (c) 2026 aetroser
 */

#include <iostream>
#include <numeric>
#include <cmath>
#include <concepts>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <array>
#include <string>

namespace
{
	struct midpointOp
	{
		[[nodiscard]] [[maybe_unused]] constexpr auto operator()(auto lhs, auto rhs) const noexcept { return std::midpoint(lhs, rhs); }
	};

	
	struct lerpOp
	{
		template <typename T>
		[[nodiscard]] [[maybe_unused]] constexpr auto operator()(T lhs, T rhs) const noexcept
		{
			if constexpr (std::is_floating_point_v<T>)
			{
				return std::lerp(lhs, rhs, T{0.5});
			}
			else
			{
				return std::lerp(lhs, rhs, 0.5);
			}
		}
	};

	template <class Op, bool UseNaiveImpl>
		requires (std::same_as<Op, midpointOp> || std::same_as<Op, lerpOp>)
	[[nodiscard]] [[maybe_unused]] int binary_search_guess(int n)
	{
		static constexpr Op op{};

		int guesses{};
		int lhs{ 0 };
		int rhs{ std::numeric_limits<int>::max() };
		int mid{};

		while (lhs < rhs)
		{
			if constexpr (!UseNaiveImpl)
			{
				mid = static_cast<int>(op(lhs, rhs));
			}
			else
			{
				if (rhs > std::numeric_limits<int>::max() - lhs)
					return -1;

				mid = (lhs + rhs) / 2;
			}

			if (n > mid)
			{ 
				lhs = mid + 1;
			}
			else
			{
				rhs = mid;
			}

			//std::cout << lhs << " <= " << mid << " <= " << rhs << '\n';

			++guesses;
		}

		return guesses;
	}

}

int main()
{
	constexpr std::array<int, 5> tests{ 0, 1, 2026, 1500000000, std::numeric_limits<int>::max() };

	for (const auto test : tests)
	{
		const auto naive_midpoint_guesses = binary_search_guess<midpointOp, true>(test);
		const auto naive_lerp_guesses = binary_search_guess<lerpOp, true>(test);

		std::cout << "Guesses for [v = " << test << ", naive_midp]:\t" << (naive_midpoint_guesses == -1 ? "inf" : std::to_string(naive_midpoint_guesses))  << '\n';
		std::cout << "Guesses for [v = " << test << ", naive_lerp]:\t" << (naive_lerp_guesses == -1 ? "inf" : std::to_string(naive_lerp_guesses)) << "\n\n";

		const auto midpoint_guesses = binary_search_guess<midpointOp, false>(test);
		const auto lerp_guesses = binary_search_guess<lerpOp, false>(test);

		std::cout << "Guesses for [v = " << test << ", midp]:\t" << (midpoint_guesses == -1 ? "inf" : std::to_string(midpoint_guesses)) << '\n';
		std::cout << "Guesses for [v = " << test << ", lerp]:\t" << (lerp_guesses == -1 ? "inf" : std::to_string(lerp_guesses)) << "\n\n";

		std::cout << "------------------------------------------------------------\n\n";
	}

	return 0;
}