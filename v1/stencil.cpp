#include <iostream>
#include <vector>
#include <mpi.h>
using namespace std;

int main(int argc, char **argv)
{
    int myrank, P;
    MPI_Init(&argc, &argv);
    MPI_Comm_size(MPI_COMM_WORLD, &P);
    MPI_Comm_rank(MPI_COMM_WORLD, &myrank);
    MPI_Request request;
    MPI_Status status;
    long double starttime = MPI_Wtime();

    // export TMPDIR=/tmp
    // mpic++ -o stencil stencil.cpp
    // mpirun --hostfile hostfile -np P ./stencil px N timestep seed stencil
    int px = atoi(argv[1]), py = int(P / px);
    int N = atoi(argv[2]);
    int timestep = atoi(argv[3]);
    int seed = atoi(argv[4]);
    int stencil = atoi(argv[5]);

    int st = (stencil - 1) / 4;
    int x = myrank / py, y = myrank % py;
    for (int nts = 0; nts < timestep; nts++)
    {
        int tag = nts * 100;
        double data[N][N];
        for (int i = 0; i < N; i++)
        {
            for (int j = 0; j < N; j++)
            {
                // srand(seed * (myrank + 10));
                // data[i][j] = abs(rand() + (i * rand() + j * myrank)) / 100;
                data[i][j] = 1;
            }
        }

        char buffer1[N * sizeof(double)], buffer2[N * sizeof(double)], buffer3[N * sizeof(double)], buffer4[N * sizeof(double)];
        double top[st][N], bottom[st][N], left[st][N], right[st][N];
        char rbuffer1[N * sizeof(double)], rbuffer2[N * sizeof(double)], rbuffer3[N * sizeof(double)], rbuffer4[N * sizeof(double)];
        int position;

        // send

        //  top
        if (x != 0)
        {
            for (int k = 0; k < st; k++)
            {
                position = 0;
                for (int i = 0; i < N; i++)
                {
                    MPI_Pack(&data[k][i], 1, MPI_DOUBLE, buffer1, N * sizeof(double), &position, MPI_COMM_WORLD);
                }
                MPI_Send(buffer1, position, MPI_PACKED, myrank - py, k + tag, MPI_COMM_WORLD);
            }
        }

        // left
        if (y != 0)
        {
            for (int k = 0; k < st; k++)
            {
                position = 0;
                for (int i = 0; i < N; i++)
                {
                    MPI_Pack(&data[i][k], 1, MPI_DOUBLE, buffer3, N * sizeof(double), &position, MPI_COMM_WORLD);
                }
                MPI_Send(buffer3, position, MPI_PACKED, myrank - 1, k + tag, MPI_COMM_WORLD);
            }
        }

        // right
        if (y != py - 1)
        {
            for (int k = 0; k < st; k++)
            {
                position = 0;
                for (int i = 0; i < N; i++)
                {
                    MPI_Pack(&data[i][N - 1 - k], 1, MPI_DOUBLE, buffer4, N * sizeof(double), &position, MPI_COMM_WORLD);
                }
                MPI_Send(buffer4, position, MPI_PACKED, myrank + 1, k + tag, MPI_COMM_WORLD);
            }
        }

        // bottom
        if (x != px - 1)
        {
            for (int k = 0; k < st; k++)
            {
                position = 0;
                for (int i = 0; i < N; i++)
                {
                    MPI_Pack(&data[N - 1 - k][i], 1, MPI_DOUBLE, buffer2, N * sizeof(double), &position, MPI_COMM_WORLD);
                }
                MPI_Send(buffer2, position, MPI_PACKED, myrank + py, k + tag, MPI_COMM_WORLD);
            }
        }

        // recv

        // top
        if (x != 0)
        {
            for (int k = 0; k < st; k++)
            {
                position = 0;
                MPI_Recv(rbuffer1, N * sizeof(double), MPI_PACKED, myrank - py, k + tag, MPI_COMM_WORLD, &status);
                for (int i = 0; i < N; i++)
                {
                    MPI_Unpack(rbuffer1, N * sizeof(double), &position, &top[k][i], 1, MPI_DOUBLE, MPI_COMM_WORLD);
                }
            }
        }

        // right
        if (y != 0)
        {
            for (int k = 0; k < st; k++)
            {
                position = 0;
                MPI_Recv(rbuffer2, N * sizeof(double), MPI_PACKED, myrank - 1, k + tag, MPI_COMM_WORLD, &status);
                for (int i = 0; i < N; i++)
                {
                    MPI_Unpack(rbuffer2, N * sizeof(double), &position, &right[k][i], 1, MPI_DOUBLE, MPI_COMM_WORLD);
                }
            }
        }

        // left
        if (y != py - 1)
        {
            for (int k = 0; k < st; k++)
            {
                position = 0;
                MPI_Recv(rbuffer3, N * sizeof(double), MPI_PACKED, myrank + 1, k + tag, MPI_COMM_WORLD, &status);
                for (int i = 0; i < N; i++)
                {
                    MPI_Unpack(rbuffer3, N * sizeof(double), &position, &left[k][i], 1, MPI_DOUBLE, MPI_COMM_WORLD);
                }
            }
        }

        // bottom
        if (x != px - 1)
        {
            for (int k = 0; k < st; k++)
            {
                position = 0;
                MPI_Recv(rbuffer4, N * sizeof(double), MPI_PACKED, myrank + py, k + tag, MPI_COMM_WORLD, &status);
                for (int i = 0; i < N; i++)
                {
                    MPI_Unpack(rbuffer4, N * sizeof(double), &position, &bottom[k][i], 1, MPI_DOUBLE, MPI_COMM_WORLD);
                }
            }
        }

        // if (myrank==0)
        // {

        //     for (int k = 0; k < st; k++)
        //     {
        //         for (int i = 0; i < N; i++)
        //         {
        //             cout << k << i << " " << myrank << " " << top[k][i] << " " << bottom[k][i] << " " << right[k][i] << " " << left[k][i] << endl;
        //         }
        //     }
        // }

        double outdata[N][N];
        double a1, a2, a3, a4, l;

        for (int i = 0; i < N; i++)
        {
            for (int j = 0; j < N; j++)
            {
                l = 1;
                for (int k = 0; k < st; k++)
                {
                    l += 4;

                    // top
                    if (i - 1 - k < 0)
                    {
                        if (x != 0)
                        {
                            a1 = top[k - i][j];
                        }
                        else
                        {
                            a1 = 0;
                            l--;
                        }
                    }
                    else
                    {
                        a1 = data[i - 1 - k][j];
                    }

                    // left
                    if (j - 1 - k < 0)
                    {
                        if (y != 0)
                        {
                            a2 = left[k - j][i];
                        }
                        else
                        {
                            a2 = 0;
                            l--;
                        }
                    }
                    else
                    {
                        a2 = data[i][j - 1 - k];
                    }

                    // bottom
                    if (i + 1 + k >= N)
                    {
                        if (x != px - 1)
                        {
                            a3 = bottom[i + 1 + k - N][j];
                        }
                        else
                        {
                            a3 = 0;
                            l--;
                        }
                    }
                    else
                    {
                        a3 = data[i + 1 + k][j];
                    }

                    // right
                    if (j + 1 + k >= N)
                    {
                        if (y != py - 1)
                        {
                            a4 = right[j + 1 + k - N][i];
                        }
                        else
                        {
                            a4 = 0;
                            l--;
                        }
                    }
                    else
                    {
                        a4 = data[i][j + 1 + k];
                    }
                    outdata[i][j] += a1 + a2 + a3 + a4;
                }
                outdata[i][j] += data[i][j];
                outdata[i][j] /= l;
            }
        }

        // // printing rank's matrix
        // if (myrank == 3)
        // {
        //     for (int i = 0; i < N; i++)
        //     {
        //         for (int j = 0; j < N; j++)
        //         {
        //             cout << myrank << "=" << outdata[i][j] << " ";
        //         }
        //         cout << endl;
        //     }
        // }
    }
    long double dt = MPI_Wtime() - starttime;
    cout << myrank << " time=" << dt << endl;
    MPI_Finalize();
    return 0;
}
