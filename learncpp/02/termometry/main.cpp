/**
 * @file      main.cpp
 * @brief     showcases forward declaration of functions inside of namespaces, how to resolve linker error
 *
 * @author    aetroser
 * @date      2026-12-31
 *
 * @copyright Copyright (c) 2026 aetroser
 */

#include <print>

namespace fahrenheit
{
	int convert(int);
}

namespace kelvin
{
	int convert(int);
}

void report(int celsius)
{
	std::println("{:<3} C = {:<3} F = {:<3} K", celsius, fahrenheit::convert(celsius), kelvin::convert(celsius));
}

int main()
{
	for (const auto test : { 100, 20, -40 })
		report(test);

	return 0;
}