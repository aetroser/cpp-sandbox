#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define MARKET_SHARE_COUNT 3

typedef enum
{
	PP_GOLD = 1,
	PP_CRYPTO = 2,
	PP_SHARES = 3
} shares;

typedef struct
{
	int first;
	int second;
} pair;

pair get_user_input()
{
	int first = 0;
	int second = 0;
	if (scanf_s("%i %i", &first, &second, 1u) < 2 || first < 0 || second < 0)
	{
		return (pair) { -1, -1 };
	}
	return (pair) { first, second };
}

int play_one_round(pair player_shares[MARKET_SHARE_COUNT], unsigned int* coins, const pair market_shares[MARKET_SHARE_COUNT])
{
	unsigned int current_coins = *coins;

	printf("#######################\n");
	printf("Aktualne ceny:\n");
	printf("0: PP-GOLD: %i\n", market_shares[0].second);
	printf("1: PP-CRYPTO: %i\n", market_shares[1].second);
	printf("2: PP-SHARES: %i\n\n", market_shares[2].second);

	printf("Twoje saldo: %u\nIlosc twoich aktywow:\n", current_coins);
	printf("PP-GOLD: %i\n", player_shares[0].second);
	printf("PP-CRYPTO: %i\n", player_shares[1].second);
	printf("PP-SHARES: %i\n", player_shares[2].second);
	printf("Ktore aktywo chcesz sprzedac i ile jednostek?:\n");
	printf("0: PP-GOLD, 1: PP-CRYPTO, 2: PP-SHARES\n");

	pair choice = get_user_input();

	if (choice.first > 2 || choice.first < 0)
		return 1;

	if (choice.second > player_shares[choice.first].second)
		printf("Operacja niedozwolona\n");
	else
	{
		player_shares[choice.first].second -= choice.second;
		current_coins += market_shares[choice.first].second * choice.second;
	}

	printf("Twoje saldo: %u\nIlosc twoich aktywow:\n", current_coins);
	printf("PP-GOLD: %i\n", player_shares[0].second);
	printf("PP-CRYPTO: %i\n", player_shares[1].second);
	printf("PP-SHARES: %i\n", player_shares[2].second);
	printf("Ktore aktywo chcesz kupic i ile jednostek?:\n");
	printf("0: PP-GOLD, 1: PP-CRYPTO, 2: PP-SHARES\n");

	choice = get_user_input();

	if (choice.first > 2 || choice.first < 0)
	{
		*coins = current_coins;
		return 1;
	}

	if (market_shares[choice.first].second * choice.second > current_coins)
		printf("Operacja niedozwolona\n");
	else
	{
		player_shares[choice.first].second += choice.second;
		current_coins -= market_shares[choice.first].second * choice.second;
	}

	*coins = current_coins;

	return 0;
}

int random_int_in_range(const int start, const int end)
{
	return rand() % (end - start + 1) + start;
}

int main(void)
{
	srand(time(NULL));
	pair player_shares[MARKET_SHARE_COUNT] = { {PP_GOLD, 5}, {PP_CRYPTO, 5}, {PP_SHARES, 5} };
	pair market_shares[MARKET_SHARE_COUNT] = { {PP_GOLD, random_int_in_range(1, 500)}, {PP_CRYPTO, random_int_in_range(1, 500)}, {PP_SHARES, random_int_in_range(1, 500)} };
	unsigned int coins = 1000;

	while (1)
	{
		if (play_one_round(player_shares, &coins, market_shares))
			return 1;

		market_shares[0].second = random_int_in_range(1, 500);
		market_shares[1].second = random_int_in_range(1, 500);
		market_shares[2].second = random_int_in_range(1, 500);

		if (coins <= 100 || coins >= 10000)
			break;
	}

	return 0;
}