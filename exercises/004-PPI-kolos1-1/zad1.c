#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define N 10

void print_matrix(const int* matrix)
{
	for (int i = 0; i < N; ++i)
	{
		for (int j = 0; j < N; ++j)
		{
			printf("%3i ", matrix[i * N + j]);
		}
		printf("\n");
	}
}

int random_int_in_range(const int start, const int end)
{
	return rand() % (end - start + 1) + start;
}

void fill_matrix_randomly(int* matrix)
{
	for (int i = 0; i < N; ++i)
	{

		for (int j = 0; j < N; ++j)
		{
			while (1)
			{
				int temp = random_int_in_range(1, 125);
				int duplicate = 0;

				for (int k = 0; k < i * N + j; ++k)
				{
					if (matrix[k] == temp)
					{
						duplicate = 1;
						break;
					}
				}

				if (duplicate)
					continue;

				matrix[i * N + j] = temp;
				break;
			}
		}
	}
}

int main(void)
{
	srand((unsigned long)time(NULL));

	int matrix[N][N] = { 0 };

	print_matrix(&matrix);

	printf("\n\n------------------\n\n");

	fill_matrix_randomly(&matrix);
	print_matrix(&matrix);

	for (int i = 0; i < N * N; ++i)
	{
		if (matrix[i / N][i % N] % 6 == 0 || matrix[i / N][i % N] % 10 == 0)
			matrix[i / N][i % N] = 0;
	}

	printf("\n\n------------------\n\n");

	print_matrix(&matrix);

	for (int i = 0; i < N; ++i)
	{
		for (int j = 0; j < N / 2; ++j)
		{
			int temp = matrix[i][j];
			matrix[i][j] = matrix[i][N - j - 1];
			matrix[i][N - j - 1] = temp;
		}
	}

	printf("\n\n------------------\n\n");

	print_matrix(&matrix);

	return 0;
}