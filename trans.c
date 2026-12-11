/*
 * trans.c - Matrix transpose B = A^T
 *
 * Each transpose function must have a prototype of the form:
 * void trans(int M, int N, int A[N][M], int B[M][N]);
 *
 * A transpose function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_transpose(int M, int N, int A[N][M], int B[M][N]);

/*
 * transpose_submit - This is the solution transpose function that you
 *     will be graded on for Part B of the assignment. Do not change
 *     the description string "Transpose submission", as the driver
 *     searches for that string to identify the transpose function to
 *     be graded.
 */
char transpose_submit_desc[] = "Transpose submission";
void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, k;
    int v0, v1, v2, v3, v4, v5, v6, v7;

    if (M == 32 && N == 32) {
        /* 8x8 blocks: one A line feeds one B column. */
        for (i = 0; i < N; i += 8) {
            for (j = 0; j < M; j += 8) {
                for (k = i; k < i + 8; k++) {
                    v0 = A[k][j];
                    v1 = A[k][j + 1];
                    v2 = A[k][j + 2];
                    v3 = A[k][j + 3];
                    v4 = A[k][j + 4];
                    v5 = A[k][j + 5];
                    v6 = A[k][j + 6];
                    v7 = A[k][j + 7];
                    B[j][k] = v0;
                    B[j + 1][k] = v1;
                    B[j + 2][k] = v2;
                    B[j + 3][k] = v3;
                    B[j + 4][k] = v4;
                    B[j + 5][k] = v5;
                    B[j + 6][k] = v6;
                    B[j + 7][k] = v7;
                }
            }
        }
    } else if (M == 64 && N == 64) {
        /* A B row and the row four below it share a cache set, so only
         * four B rows can be live at once.  The top half of each block is
         * staged in B's top-right quadrant and moved one row pair at a
         * time: finishing B row j+k before B row j+4+k evicts it keeps
         * the staged line out of the next round. */
        for (i = 0; i < N; i += 8) {
            for (j = 0; j < M; j += 8) {
                for (k = 0; k < 4; ++k) {
                    v0 = A[i + k][j];
                    v1 = A[i + k][j + 1];
                    v2 = A[i + k][j + 2];
                    v3 = A[i + k][j + 3];
                    v4 = A[i + k][j + 4];
                    v5 = A[i + k][j + 5];
                    v6 = A[i + k][j + 6];
                    v7 = A[i + k][j + 7];

                    B[j][i + k] = v0;
                    B[j + 1][i + k] = v1;
                    B[j + 2][i + k] = v2;
                    B[j + 3][i + k] = v3;

                    B[j][i + k + 4] = v4;
                    B[j + 1][i + k + 4] = v5;
                    B[j + 2][i + k + 4] = v6;
                    B[j + 3][i + k + 4] = v7;
                }

                /* Each round completes one pair of B rows: read the staged
                 * values first, then overwrite them. */
                for (k = 0; k < 4; ++k) {
                    v0 = B[j + k][i + 4];
                    v1 = B[j + k][i + 5];
                    v2 = B[j + k][i + 6];
                    v3 = B[j + k][i + 7];

                    v4 = A[i + 4][j + k];
                    v5 = A[i + 5][j + k];
                    v6 = A[i + 6][j + k];
                    v7 = A[i + 7][j + k];

                    B[j + k][i + 4] = v4;
                    B[j + k][i + 5] = v5;
                    B[j + k][i + 6] = v6;
                    B[j + k][i + 7] = v7;

                    B[j + 4 + k][i] = v0;
                    B[j + 4 + k][i + 1] = v1;
                    B[j + 4 + k][i + 2] = v2;
                    B[j + 4 + k][i + 3] = v3;
                }

                for (k = 4; k < 8; ++k) {
                    v0 = A[i + k][j + 4];
                    v1 = A[i + k][j + 5];
                    v2 = A[i + k][j + 6];
                    v3 = A[i + k][j + 7];

                    B[j + 4][i + k] = v0;
                    B[j + 5][i + k] = v1;
                    B[j + 6][i + k] = v2;
                    B[j + 7][i + k] = v3;
                }
            }
        }
    } else {
        /* Generic 16x16 blocking for sizes that are not multiples of 16
         * (the graded case is 61x67).  One A row is read eight values at
         * a time so the line is used before the B stores can evict it. */
        for (i = 0; i < N; i += 16) {
            for (j = 0; j < M; j += 16) {
                for (k = i; k < i + 16 && k < N; k++) {
                    int c;
                    for (c = j; c + 8 <= j + 16 && c + 8 <= M; c += 8) {
                        v0 = A[k][c];
                        v1 = A[k][c + 1];
                        v2 = A[k][c + 2];
                        v3 = A[k][c + 3];
                        v4 = A[k][c + 4];
                        v5 = A[k][c + 5];
                        v6 = A[k][c + 6];
                        v7 = A[k][c + 7];
                        B[c][k] = v0;
                        B[c + 1][k] = v1;
                        B[c + 2][k] = v2;
                        B[c + 3][k] = v3;
                        B[c + 4][k] = v4;
                        B[c + 5][k] = v5;
                        B[c + 6][k] = v6;
                        B[c + 7][k] = v7;
                    }
                    for (; c < j + 16 && c < M; c++)
                        B[c][k] = A[k][c];
                }
            }
        }
    }
}

/*
 * You can define additional transpose functions below. We've defined
 * a simple one below to help you get started.
 */

/*
 * trans - A simple baseline transpose function, not optimized for the cache.
 */
char trans_desc[] = "Simple row-wise scan transpose";
void trans(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; j++) {
            tmp = A[i][j];
            B[j][i] = tmp;
        }
    }

}

/*
 * registerFunctions - This function registers your transpose
 *     functions with the driver.  At runtime, the driver will
 *     evaluate each of the registered functions and summarize their
 *     performance. This is a handy way to experiment with different
 *     transpose strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerTransFunction(transpose_submit, transpose_submit_desc);

    /* Register any additional transpose functions */
    registerTransFunction(trans, trans_desc);

}

/*
 * is_transpose - This helper function checks if B is the transpose of
 *     A. You can check the correctness of your transpose by calling
 *     it before returning from the transpose function.
 */
int is_transpose(int M, int N, int A[N][M], int B[M][N])
{
    int i, j;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; ++j) {
            if (A[i][j] != B[j][i]) {
                return 0;
            }
        }
    }
    return 1;
}
