/**
 * @file      1.cpp
 * @brief     Program pisze program
 *
 * @author    aetroser
 * @date      2026-12-27
 *
 * @copyright Copyright (c) 2026 aetroser
 */

#include <iostream>

int main()
{
	int number{};

	std::cin >> number;

	std::cout << "#include <iostream>\n\nint main()\n{\n\tstd::cout << \"Szczesliwa liczba: " << number << "\\n\";\n\treturn 0;\n}";

	return 0;
}