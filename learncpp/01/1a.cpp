/**
 * @file      1a.cpp
 * @brief     Paragon
 *
 * @author    aetroser
 * @date      2026-12-27
 *
 * @copyright Copyright (c) 2026 aetroser
 */

#include <iostream>
#include <print>

int main()
{
	std::println("{:=^30}", " SKLEP ");
	std::println("{:14}{:4}{:12.2f}", "chleb", 2, 9.);
	std::println("{:14}{:4}{:12.2f}", "mleko", 3, 11.37);
	std::println("{:14}{:4}{:12.2f}", "ser", 1, 12.4);
	std::println("{:-^30}", "");
	std::println("{:15}{:15.2f}", "RAZEM", 32.77);

	return 0;
}