#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>


#define N 15
#define MAX_LEN 7

void print_board(const char matrix[N][N])
{
	for (int i = 0; i < N + 1; ++i)
	{
		for (int j = 0; j < N + 1; ++j)
		{
			int row = i - 1;
			int col = j - 1;

			if ((i == 0 && j > 0) || (i > 0 && j == 0))
			{
				printf("%3i", i ? row : col);
				continue;
			}

			printf("%3c", (char)matrix[row][col]);
		}
		printf("\n");
	}
}

void insert_into_board(const int row, const int col, char matrix[N][N], const char text[MAX_LEN], const int size)
{
	if (row >= N || col >= N)
		return;

	int c = 0;
	for (int j = col; j < N && c < size; ++j)
	{
		if (matrix[row][j] != '_')
			continue;
		matrix[row][j] = text[c++];
	}

}

int main(void)
{
	char matrix[N][N] = { 0 };
	char some_text[MAX_LEN + 1] = { 0 };
	int row = 0;
	int col = 0;
	int size = 0;

	for (int i = 0; i < N * N; ++i)
	{
		matrix[i / N][i % N] = '_';
	}

	matrix[7][7] = 'A';

	print_board(matrix);
	printf("Podaj wyraz: ");
	for (int i = 0; i < MAX_LEN; ++i)
	{
		char temp = ' ';

		if (scanf("%c", &temp) < 1)
		{
			return 1;
		}

		if (temp == ' ' || temp == '\n' || temp == '\0')
			break;

		some_text[i] = temp;
		++size;
	}

	printf("Podaj pozycje: ");
	scanf("%u %u", &row, &col, 1u);

	printf("AAA: ");
	for (int i = 0; i < MAX_LEN; ++i)
	{
		printf("%c", some_text[i]);
	}

	printf("\n");

	insert_into_board(row, col, matrix, &some_text[0], size);

	print_board(matrix);

	return 0;
}