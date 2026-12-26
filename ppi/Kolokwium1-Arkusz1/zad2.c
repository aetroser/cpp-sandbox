#include <stdio.h>
#include <stdlib.h>

#define N 3
#define MAX_STEPS 500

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

int is_any_of(int check, int checks[], int size)
{
	for (int i = 0; i < size; ++i)
		if (check == checks[i])
			return 1;
	return 0;
}

int main(void)
{
	int zamek[N][N] = { {1, 2, 3}, {4, 5, 6}, {7, 8, 9} };
	int dozwolone_ruchy[5] = { 'G', 'P', 'D', 'L', '!' };

	int size = 0;
	int wprowadzone_kroki[MAX_STEPS] = { 0 };
	int kod[MAX_STEPS / 2] = { 0 };
	int dlugosc_podanego_kodu = 0;
	int dlugosc_kodu = 0;
	int row = 1;
	int col = 1;

	print_matrix(&zamek[0][0]);

	printf("Podaj tekst o maksymalnej dlugosci 500 znakow: ");

	for (int i = 0; i < MAX_STEPS; ++i)
	{
		int temp = ' ';

		if (scanf_s("%c", &temp, 1u) < 1)
		{
			printf("Znaleziono przynajmniej jeden znak nie zgodny z wymaganiami\n");
			return 1;
		}

		if (!is_any_of(temp, dozwolone_ruchy, 5))
			break;

		//printf("c: %c\n", temp);

		if (temp == '!')
			++dlugosc_podanego_kodu;

		wprowadzone_kroki[i] = temp;
		++size;
	}

	printf("Podaj dlugosc poszukiwanego kodu: ");
	scanf_s(" %i", &dlugosc_kodu, 1u);

	if (dlugosc_podanego_kodu != dlugosc_kodu)
	{
		printf("Dlugosc szukanego hasla jest bledna\n");
		return 2;
	}
	int dl = 0;
	for (int i = 0; i < size; ++i)
	{
		int temp = wprowadzone_kroki[i];


		if (temp == '!')
		{
			kod[dl] = zamek[row][col];
			++dl;
		}

		if (temp == 'G' && row > 0)
			--row;
		else if (temp == 'P' && col < 2)
			++col;
		else if (temp == 'D' && row < 2)
			++row;
		else if (temp == 'L' && col > 0)
			--col;
	}

	for (int i = 0; i < dlugosc_kodu; ++i)
	{
		printf("%i", kod[i]);
	}

	return 0;
}