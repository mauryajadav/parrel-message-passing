#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include "mpi.h"

// #pragma prutor-mpi-args: -np 12 -ppn 4
// #pragma prutor-mpi-sysargs: 4 16777216 10 1

int main(int argc, char **argv)
{
    int myrank, P;
    MPI_Init(&argc, &argv);
    MPI_Comm_size(MPI_COMM_WORLD, &P);
    MPI_Comm_rank(MPI_COMM_WORLD, &myrank);
    MPI_Request request;
    MPI_Status status;
    long double starttime, max_time;
    long double starttime2, max_time2;

    MPI_Group g_group;
    MPI_Comm_group(MPI_COMM_WORLD, &g_group);

    // export TMPDIR=/tmp
    // mpic++ -o stencil stencil.cpp
    // mpirun --hostfile hostfile -np P ./stencil px N timestep seed stencil
    int px = atoi(argv[1]), py = (P / px);
    int N = sqrt(atoi(argv[2]));
    int timestep = atoi(argv[3]);
    int seed = atoi(argv[4]);
    int stencil = 9;

    int st = (stencil - 1) / 4;
    int x = myrank / px, y = myrank % px;

    double data[N][N];
    double data_with_leader[N][N];

    for (int i = 0; i < N; i++)
    {
        for (int j = 0; j < N; j++)
        {
            srand(seed * (myrank + 10));
            data[i][j] = abs(rand() + (i * rand() + j * myrank)) / 100;
            // data_with_leader[i][j] = i + j;
        }
    }

    starttime = MPI_Wtime();
    // Main Loop where each timestep is run
    for (int nts = 0; nts < timestep; nts++)
    {
        int tag = nts * 100;

        char buffer1[N * sizeof(double)], buffer2[N * sizeof(double)], buffer3[N * sizeof(double)], buffer4[N * sizeof(double)];
        double top[st][N], bottom[st][N], left[st][N], right[st][N];
        char rbuffer1[N * sizeof(double)], rbuffer2[N * sizeof(double)], rbuffer3[N * sizeof(double)], rbuffer4[N * sizeof(double)];
        int position;

        // send

        int count = 0;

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
                MPI_Send(buffer1, position, MPI_PACKED, myrank - px, k + tag, MPI_COMM_WORLD);
            }

            for (int k = 0; k < st; k++)
            {
                position = 0;
                MPI_Recv(rbuffer1, N * sizeof(double), MPI_PACKED, myrank - px, k + tag, MPI_COMM_WORLD, &status);
                for (int i = 0; i < N; i++)
                {
                    MPI_Unpack(rbuffer1, N * sizeof(double), &position, &top[k][i], 1, MPI_DOUBLE, MPI_COMM_WORLD);
                }
            }
            count++;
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

            for (int k = 0; k < st; k++)
            {
                position = 0;
                MPI_Recv(rbuffer2, N * sizeof(double), MPI_PACKED, myrank - 1, k + tag, MPI_COMM_WORLD, &status);
                for (int i = 0; i < N; i++)
                {
                    MPI_Unpack(rbuffer2, N * sizeof(double), &position, &right[k][i], 1, MPI_DOUBLE, MPI_COMM_WORLD);
                }
            }
            count++;
        }

        // right
        if (y != px - 1)
        {
            for (int k = 0; k < st; k++)
            {
                position = 0;
                for (int i = 0; i < N; i++)
                {
                    MPI_Pack(&data[i][N - k - 1], 1, MPI_DOUBLE, buffer4, N * sizeof(double), &position, MPI_COMM_WORLD);
                }
                MPI_Send(buffer4, position, MPI_PACKED, myrank + 1, k + tag, MPI_COMM_WORLD);
            }

            for (int k = 0; k < st; k++)
            {
                position = 0;
                MPI_Recv(rbuffer3, N * sizeof(double), MPI_PACKED, myrank + 1, k + tag, MPI_COMM_WORLD, &status);
                for (int i = 0; i < N; i++)
                {
                    MPI_Unpack(rbuffer3, N * sizeof(double), &position, &left[k][i], 1, MPI_DOUBLE, MPI_COMM_WORLD);
                }
            }

            count++;
        }

        // bottom
        if (x != py - 1)
        {
            for (int k = 0; k < st; k++)
            {
                position = 0;
                for (int i = 0; i < N; i++)
                {
                    MPI_Pack(&data[N - k - 1][i], 1, MPI_DOUBLE, buffer2, N * sizeof(double), &position, MPI_COMM_WORLD);
                }
                MPI_Send(buffer2, position, MPI_PACKED, myrank + px, k + tag, MPI_COMM_WORLD);
            }

            for (int k = 0; k < st; k++)
            {
                position = 0;
                MPI_Recv(rbuffer4, N * sizeof(double), MPI_PACKED, myrank + px, k + tag, MPI_COMM_WORLD, &status);
                for (int i = 0; i < N; i++)
                {
                    MPI_Unpack(rbuffer4, N * sizeof(double), &position, &bottom[k][i], 1, MPI_DOUBLE, MPI_COMM_WORLD);
                }
            }

            count++;
        }

        double outdata[N][N];
        for (int i = 0; i < N; i++)
        {
            for (int j = 0; j < N; j++)
                outdata[i][j] = 0.0;
        }
        double a1, a2, a3, a4, l;
        // Loop below checks whether the point is on the boundary or not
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
                            a2 = right[k - j][i];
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
                        if (x != py - 1)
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
                        if (y != px - 1)
                        {
                            a4 = left[j + 1 + k - N][i];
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
        // Update the data array with the new values
        for (int i = 0; i < N; i++)
        {
            for (int j = 0; j < N; j++)
                data[i][j] = outdata[i][j];
        }
    }
    long double dt = MPI_Wtime() - starttime;

    MPI_Reduce(&dt, &max_time, 1, MPI_LONG_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
    if (myrank == 0)
        printf("Time without leader= %Lf\n", max_time);

    // --------------------------------------------------------------------------------------------------------------------------------------
    // --------------------------------------------------------------------------------------------------------------------------------------
    // --------------------------------------------------------------------------------------------------------------------------------------

    for (int i = 0; i < N; i++)
    {
        for (int j = 0; j < N; j++)
        {
            srand(seed * (myrank + 10));
            data_with_leader[i][j] = abs(rand() + (i * rand() + j * myrank)) / 100;
            // data_with_leader[i][j] = 24;
        }
    }

    starttime2 = MPI_Wtime();
    for (int nts = 0; nts < timestep; nts++)
    {
        int tag = nts * 100;

        char buffer1[N * sizeof(double)], buffer2[N * sizeof(double)], buffer3[N * sizeof(double)], buffer4[N * sizeof(double)];
        double top[st][N], bottom[st][N], left[st][N], right[st][N];
        char rbuffer1[N * sizeof(double)], rbuffer2[N * sizeof(double)], rbuffer3[N * sizeof(double)], rbuffer4[N * sizeof(double)];
        int position;

        // send

        int count = 0;

        int ranks[px];
        int leader_rank = myrank - (myrank % px);
        for (int i = 0; i < px; i++)
        {
            ranks[i] = leader_rank + i;
        }

        MPI_Group new_group;
        MPI_Group_incl(g_group, px, ranks, &new_group);

        MPI_Comm new_comm;
        MPI_Comm_create_group(MPI_COMM_WORLD, new_group, myrank / px, &new_comm);

        double send_data_to_top[st][N * px];
        double receive_data_from_top[st][N * px];
        double send_data_to_bottom[st][N * px];
        double receive_data_from_bottom[st][N * px];

        //  top
        if (x != 0)
        {
            for (int k = 0; k < st; k++)
            {
                MPI_Gather(data_with_leader[k], N, MPI_DOUBLE, send_data_to_top[k], N, MPI_DOUBLE, 0, new_comm);
                if (myrank == leader_rank)
                    MPI_Send(send_data_to_top[k], N * px, MPI_DOUBLE, myrank - px, k + tag, MPI_COMM_WORLD);
            }

            for (int k = 0; k < st; k++)
            {
                if (myrank == leader_rank)
                    MPI_Recv(receive_data_from_top[k], N * px, MPI_DOUBLE, myrank - px, k + tag, MPI_COMM_WORLD, &status);
                MPI_Scatter(receive_data_from_top[k], N, MPI_DOUBLE, top[k], N, MPI_DOUBLE, 0, new_comm);
            }

            count++;
        }

        // bottom
        if (x != py - 1)
        {
            for (int k = 0; k < st; k++)
            {
                MPI_Gather(data_with_leader[N - k - 1], N, MPI_DOUBLE, send_data_to_bottom[k], N, MPI_DOUBLE, 0, new_comm);
                if (myrank == leader_rank)
                    MPI_Send(send_data_to_bottom[k], N * px, MPI_DOUBLE, myrank + px, k + tag, MPI_COMM_WORLD);
            }

            for (int k = 0; k < st; k++)
            {
                if (myrank == leader_rank)
                    MPI_Recv(receive_data_from_bottom[k], N * px, MPI_DOUBLE, myrank + px, k + tag, MPI_COMM_WORLD, &status);
                MPI_Scatter(receive_data_from_bottom[k], N, MPI_DOUBLE, bottom[k], N, MPI_DOUBLE, 0, new_comm);
            }

            count++;
        }

        // left
        if (y != 0)
        {
            for (int k = 0; k < st; k++)
            {
                position = 0;
                for (int i = 0; i < N; i++)
                {
                    MPI_Pack(&data_with_leader[i][k], 1, MPI_DOUBLE, buffer3, N * sizeof(double), &position, MPI_COMM_WORLD);
                }
                MPI_Send(buffer3, position, MPI_PACKED, myrank - 1, k + tag, MPI_COMM_WORLD);
            }

            for (int k = 0; k < st; k++)
            {
                position = 0;
                MPI_Recv(rbuffer2, N * sizeof(double), MPI_PACKED, myrank - 1, k + tag, MPI_COMM_WORLD, &status);
                for (int i = 0; i < N; i++)
                {
                    MPI_Unpack(rbuffer2, N * sizeof(double), &position, &right[k][i], 1, MPI_DOUBLE, MPI_COMM_WORLD);
                }
            }
            count++;
        }

        // right
        if (y != px - 1)
        {
            for (int k = 0; k < st; k++)
            {
                position = 0;
                for (int i = 0; i < N; i++)
                {
                    MPI_Pack(&data_with_leader[i][N - k - 1], 1, MPI_DOUBLE, buffer4, N * sizeof(double), &position, MPI_COMM_WORLD);
                }
                MPI_Send(buffer4, position, MPI_PACKED, myrank + 1, k + tag, MPI_COMM_WORLD);
            }

            for (int k = 0; k < st; k++)
            {
                position = 0;
                MPI_Recv(rbuffer3, N * sizeof(double), MPI_PACKED, myrank + 1, k + tag, MPI_COMM_WORLD, &status);
                for (int i = 0; i < N; i++)
                {
                    MPI_Unpack(rbuffer3, N * sizeof(double), &position, &left[k][i], 1, MPI_DOUBLE, MPI_COMM_WORLD);
                }
            }

            count++;
        }

        double outdata[N][N];
        for (int i = 0; i < N; i++)
        {
            for (int j = 0; j < N; j++)
                outdata[i][j] = 0.0;
        }
        double a1, a2, a3, a4, l;
        // Loop below checks whether the point is on the boundary or not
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
                        a1 = data_with_leader[i - 1 - k][j];
                    }

                    // left
                    if (j - 1 - k < 0)
                    {
                        if (y != 0)
                        {
                            a2 = right[k - j][i];
                        }
                        else
                        {
                            a2 = 0;
                            l--;
                        }
                    }
                    else
                    {
                        a2 = data_with_leader[i][j - 1 - k];
                    }

                    // bottom
                    if (i + 1 + k >= N)
                    {
                        if (x != py - 1)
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
                        a3 = data_with_leader[i + 1 + k][j];
                    }

                    // right
                    if (j + 1 + k >= N)
                    {
                        if (y != px - 1)
                        {
                            a4 = left[j + 1 + k - N][i];
                        }
                        else
                        {
                            a4 = 0;
                            l--;
                        }
                    }
                    else
                    {
                        a4 = data_with_leader[i][j + 1 + k];
                    }
                    outdata[i][j] += a1 + a2 + a3 + a4;
                }
                outdata[i][j] += data_with_leader[i][j];
                outdata[i][j] /= l;
            }
        }
        // Update the data array with the new values
        for (int i = 0; i < N; i++)
        {
            for (int j = 0; j < N; j++)
                data_with_leader[i][j] = outdata[i][j];
        }
    }
    long double dt2 = MPI_Wtime() - starttime2;

    MPI_Reduce(&dt2, &max_time2, 1, MPI_LONG_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
    if (myrank == 0)
        printf("Time with leader= %Lf\n", max_time2);
    // printf("%f %f\n",data[N-1][0], data_with_leader[N-1][0]);
    MPI_Finalize();
    return 0;
}