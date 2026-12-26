/**
 * @file      8.cpp
 * @brief     mandelbrot
 *
 * @author    aetroser
 * @date      2026-12-26
 *
 * @copyright Copyright (c) 2026 aetroser
 */

#include <iostream>
#include <cmath>

constexpr auto limit{ 100 };

struct Imag
{
	double Re{};
	double Im{};

	double modulus() const
	{
		return std::sqrt(Re * Re + Im * Im);
	}

	Imag& square()
	{
		double t = Re;
		Re = Re * Re - Im * Im;
		Im = 2 * t * Im;
		return *this;
	}
};

Imag operator+(const Imag& lhs, const Imag& rhs)
{
	Imag t{ lhs };
	t.Re += rhs.Re;
	t.Im += rhs.Im;
	return t;
}

int func(Imag z, Imag c, int steps = 0)
{
	if (z.modulus() > 2.)
		return steps;

	if (steps > limit)
		return 101;

	return func( z.square() + c, c, ++steps);
}

int main()
{
	constexpr auto screen_width{ 64*18 };
	constexpr auto screen_height{ 25*18 };

	constexpr auto real_range{ 3.1 };
	constexpr auto imag_range{ 2.4 };
	constexpr auto real_min{ -2.2 };
	constexpr auto imag_min{ -1.2 };

	constexpr auto real_inc{ real_range / (screen_width - 1)};
	constexpr auto imag_inc{ imag_range / (screen_height - 1)};

	for (auto i = 0; i < screen_height; ++i)
	{
		for (auto j = 0; j < screen_width; ++j)
		{
			Imag c{ real_min + real_inc * j, imag_min + imag_inc * i };
			auto s = func({}, c);

			std::cout << (s >= limit ? '#' : s > 12 ? '+' : s > 6 ? '-' : s > 4 ? '.' : ' ');
		}
		std::cout << '\n';
	}


	return 0;
}