#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#define ANSI_COLOR_RED     "\x1b[31m"
#define ANSI_COLOR_GREEN   "\x1b[32m"
#define ANSI_COLOR_RESET   "\x1b[0m"

#define C1 1
#define C2 10
#define C3 15
#define ROTL(a,b) ((a<<b)|(a>>(32-b)))

static inline void lin444_r1(uint32_t* din, uint32_t* dout)
{
	dout[0] = din[0] ^ ROTL(din[1], C1) ^ ROTL(din[2], C2) ^ ROTL(din[3], C3);
	dout[1] = din[1] ^ ROTL(din[2], C1) ^ ROTL(din[3], C2) ^ ROTL(dout[0], C3);
	dout[2] = din[2] ^ ROTL(din[3], C1) ^ ROTL(dout[0], C2) ^ ROTL(dout[1], C3);
	dout[3] = din[3] ^ ROTL(dout[0], C1) ^ ROTL(dout[1], C2) ^ ROTL(dout[2], C3);
}

uint8_t **matrix;

void create_matrix()
{
	matrix = (uint8_t**)calloc(128, sizeof(uint8_t*));
	if (matrix == NULL) {
		printf("Memory allocation failed\n");
		return;
	}
	for (int i = 0;i < 128;i++) {
		matrix[i] = (uint8_t*)calloc(128, sizeof(uint8_t));
		if (matrix[i] == NULL) {
			printf("Memory allocation failed\n");
			for (int j = 0;j < i;j++) free(matrix[j]);
			free(matrix);
			return;
		}
	}
	for (int b = 0;b < 128;b++) {
		uint32_t din[4] = { 0 }, dout[4] = { 0 };
		din[b / 32] = (1 << b % 32);
		lin444_r1(din, dout);
		for (int i = 0;i < 128;i++) {
			if (dout[i / 32] & (1 << (i % 32))) {
				matrix[b][i] = 1;
			}
			//if ((i & 7) == 0) printf(" ");
			//printf("%s%d", matrix[b][i] ? ANSI_COLOR_GREEN : ANSI_COLOR_RESET, matrix[b][i]);
		}
		//printf("%s\n", ANSI_COLOR_RESET);
		//if ((b & 7) == 7) printf("\n");
	}
}

void free_matrix()
{
	for (int i = 0;i < 128;i++) free(matrix[i]);
	free(matrix);
}

void apply_s(int* state)
{
	for (int s = 0;s < 16;s++) {	// enumerate s-boxes
		int max_entropy = 0;
		for (int i = 0;i < 8;i++) {	// enumerat bits in every s-box
			if (max_entropy < state[s * 8 + i]) max_entropy = state[s * 8 + i];
		}
		for (int i = 0;i < 8;i++) {	// spread entropy across s-box
			state[s * 8 + i] = max_entropy;
		}
	}
}

int max(int a, int b) {
	return (a > b) ? a : b;
}

void apply_l(int** state)
{
	int* new_state = (int*)calloc(128, sizeof(int));
	if (new_state == NULL) {
		printf("Memory allocation failed\n");
		return;
	}
	for (int i = 0;i < 128;i++) {
		if (state[0][i]) {
			for (int j = 0;j < 128;j++) {
				if ((i & 0xf8) == (j & 0xf8)) {
					new_state[j] = max(state[0][i], new_state[j]);
				}
				else if (matrix[i][j]) {
					new_state[j] += state[0][i];
				}
			}
		}
	}
	int* tmp = state[0];
	state[0] = new_state;
	free(tmp);
}

void print_state(int* state)
{
	printf("\n");
	for (int i = 0;i < 128;i++)
		printf("%3d ", state[i]);
	printf("\n");
}

void print_state_result(int* state)
{
	int min = 65536;
	float avg = 0;
	for (int i = 0;i < 128;i++) {
		if (state[i] < min) min = state[i];
		avg += state[i];
	}
	printf("%d (%.2f)\t", min, avg / 128.0);
}

void trail_founder()
{
	printf("Min(Avg):\tRound 1\t\tRound 2\t\tRound 3\t\tRound 4\nStarting bit");
	for (int bitn = 0; bitn < 128; bitn += 8)
	{
		printf("\n%d\t\t", bitn);
		int* state = (int*)calloc(128, sizeof(int));
		if (state == NULL) {
			printf("Memory allocation failed\n");
			return;
		}
		state[bitn] = 1;
		for (int r = 0;r < 4;r++) {	// several rounds to go
			apply_s(state);
			//print_state(state);	// uncomment to see activation spreading
			apply_l(&state);
			//print_state(state);	// uncomment to see activation spreading
			print_state_result(state);
		}
		free(state);
	}
}

int main(int argc, char* argv[]) {
	create_matrix();
	trail_founder();
	free_matrix();
	return 0;
}