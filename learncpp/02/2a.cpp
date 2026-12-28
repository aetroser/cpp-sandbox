/**
 * @file      2a.cpp
 * @brief     Makra
 *
 * @author    aetroser
 * @date      2026-12-28
 *
 * @copyright Copyright (c) 2026 aetroser
 */

#define TEXT(x) #x
#ifndef TEXT
#endif
#define GLUE(a, b) a##b
#ifndef GLUE
#endif

#define SHOW(x) x
#define SQUARE(x) x*x

#include <iostream>

int main()
{
	std::cout << SHOW(7 / 2.) << '\n';
	std::cout << SQUARE(4) << '\n';

	// SQUARE(x) to x * x, in this case x = 1 + 2
	// 1 +	2 * 1 +	 2	=
	// 1 +  2 * 1 +	 2	=
	// 1 +	2	  +	 2	=
	// 1 +	4			=
	// 5
	// Does not work like (1 + 2)(1 + 2)
	std::cout << SHOW(SQUARE(1 + 2)) << '\n';

	return 0;
}