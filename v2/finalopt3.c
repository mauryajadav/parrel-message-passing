#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include "mpi.h"

// #pragma prutor-mpi-args: -np 12 -ppn 4
// #pragma prutor-mpi-sysargs: 4 16777216 10 1
// #pragma prutor-mpi-sysargs: 4 67108864 10 1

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
    double outdata[N][N];
    int i, j, k, nts;
    for( i = 0; i < N; i++)
    {
        for( j = 0; j < N; j++)
        {
            srand(seed * (myrank + 10));
            data[i][j] = abs(rand() + (i * rand() + j * myrank)) / 100;
            // data[i][j] = i + j;
        }
    }

    starttime = MPI_Wtime();
    // Main Loop where each timestep is run
    for( nts = 0; nts < timestep; nts++)
    {
        int tag = nts * 100;

        // send

        double top[2 * N], bottom[2 * N], left[2 * N], right[2 * N];

        double send_data_to_top[2 * N];
        double send_data_to_bottom[2 * N];
        double send_data_to_right[2 * N];
        double send_data_to_left[2 * N];

        // double recv_data_from_top[2 * N];
        // double recv_data_from_bottom[2 * N];
        // double recv_data_from_right[2 * N];
        // double recv_data_from_left[2 * N];

        //  top
        if (x != 0)
        {

            for( k = 0; k < st; k++)
            {
                for( i = 0; i < N; i++)
                {
                    send_data_to_top[k * N + i] = data[k][i];
                }
            }
            if ((myrank / px) % 2 == 0)
            {
                MPI_Send(send_data_to_top, 2 * N, MPI_DOUBLE, myrank - px, tag, MPI_COMM_WORLD);

                MPI_Recv(top, 2 * N, MPI_DOUBLE, myrank - px, tag, MPI_COMM_WORLD, &status);
            }
            else
            {
                MPI_Recv(top, 2 * N, MPI_DOUBLE, myrank - px, tag, MPI_COMM_WORLD, &status);

                MPI_Send(send_data_to_top, 2 * N, MPI_DOUBLE, myrank - px, tag, MPI_COMM_WORLD);
            }
        }

        // bottom
        if (x != py - 1)
        {
            for( k = 0; k < st; k++)
            {
                for( i = 0; i < N; i++)
                {
                    send_data_to_bottom[k * N + i] = data[N - k - 1][i];
                }
            }
            if ((myrank / px) % 2 == 0)
            {
                MPI_Send(send_data_to_bottom, 2 * N, MPI_DOUBLE, myrank + px, tag, MPI_COMM_WORLD);
                MPI_Recv(bottom, 2 * N, MPI_DOUBLE, myrank + px, tag, MPI_COMM_WORLD, &status);
            }
            else
            {
                MPI_Recv(bottom, 2 * N, MPI_DOUBLE, myrank + px, tag, MPI_COMM_WORLD, &status);
                MPI_Send(send_data_to_bottom, 2 * N, MPI_DOUBLE, myrank + px, tag, MPI_COMM_WORLD);
            }
        }

        // left
        if (y != 0)
        {
            for( k = 0; k < st; k++)
            {
                for( i = 0; i < N; i++)
                {
                    send_data_to_left[k * N + i] = data[i][k];
                }
            }
            if (myrank % 2 == 0)
            {
                MPI_Send(send_data_to_left, 2 * N, MPI_DOUBLE, myrank - 1, tag, MPI_COMM_WORLD);
                MPI_Recv(right, 2 * N, MPI_DOUBLE, myrank - 1, tag, MPI_COMM_WORLD, &status);
            }
            else
            {
                MPI_Recv(right, 2 * N, MPI_DOUBLE, myrank - 1, tag, MPI_COMM_WORLD, &status);
                MPI_Send(send_data_to_left, 2 * N, MPI_DOUBLE, myrank - 1, tag, MPI_COMM_WORLD);
            }
        }

        // right
        if (y != px - 1)
        {
            for( k = 0; k < st; k++)
            {
                for( i = 0; i < N; i++)
                {
                    send_data_to_right[k * N + i] = data[i][N - k - 1];
                }
            }
            if (myrank % 2 == 0)
            {
                MPI_Send(send_data_to_right, 2 * N, MPI_DOUBLE, myrank + 1, tag, MPI_COMM_WORLD);
                MPI_Recv(left, 2 * N, MPI_DOUBLE, myrank + 1, tag, MPI_COMM_WORLD, &status);
            }
            else
            {
                MPI_Recv(left, 2 * N, MPI_DOUBLE, myrank + 1, tag, MPI_COMM_WORLD, &status);
                MPI_Send(send_data_to_right, 2 * N, MPI_DOUBLE, myrank + 1, tag, MPI_COMM_WORLD);
            }
        }

        double a1, a2, a3, a4, l;
        // Loop below checks whether the point is on the boundary or not
        for( i = 0; i < N; i++)
        {
            for( j = 0; j < N; j++)
            {
                l = 1;
                for( k = 0; k < st; k++)
                {
                    l += 4;

                    // top
                    if (i - 1 - k < 0)
                    {
                        if (x != 0)
                        {
                            // a1 = top[[k - i][j]];
                            a1 = top[N * k + j];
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
                            // a2 = right[k - j][i];
                            a2 = right[N * k + i];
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
                            // a3 = bottom[i + 1 + k - N][j];
                            a3 = bottom[N * k + j];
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
                            // a4 = left[j + 1 + k - N][i];
                            a4 = left[N * k + i];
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
                    if (!k)
                        outdata[i][j] = 0.0;
                    outdata[i][j] += a1 + a2 + a3 + a4;
                }
                outdata[i][j] += data[i][j];
                outdata[i][j] /= l;
            }
        }
        // Update the data array with the new values
        for( i = 0; i < N; i++)
        {
            for( j = 0; j < N; j++)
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

    for( i = 0; i < N; i++)
    {
        for( j = 0; j < N; j++)
        {
            srand(seed * (myrank + 10));
            data[i][j] = abs(rand() + (i * rand() + j * myrank)) / 100;
            // data[i][j] = 24;
        }
    }

    starttime2 = MPI_Wtime();

    int ranks[px];
    int leader_rank = myrank - (myrank % px);
    for( i = 0; i < px; i++)
    {
        ranks[i] = leader_rank + i;
    }

    MPI_Group new_group;
    MPI_Group_incl(g_group, px, ranks, &new_group);

    MPI_Comm new_comm;
    MPI_Comm_create_group(MPI_COMM_WORLD, new_group, myrank / px, &new_comm);

    for( nts = 0; nts < timestep; nts++)
    {
        int tag = nts * 100;

        double top[2 * N], bottom[2 * N], left[2 * N], right[2 * N];

        // send

        double send_data_to_top[2 * N * px];
        double receive_data_from_top[2 * N * px];
        double send_data_to_bottom[2 * N * px];
        double receive_data_from_bottom[2 * N * px];

        double send_data_to_right[2 * N];
        double send_data_to_left[2 * N];

        double send_top_data_to_leader[2 * N];
        double send_bottom_data_to_leader[2 * N];
        //  top
        if (x != 0)
        {
            for( k = 0; k < st; k++)
            {
                for( i = 0; i < N; i++)
                {
                    send_top_data_to_leader[k * N + i] = data[k][i];
                }
            }

            MPI_Gather(send_top_data_to_leader, 2 * N, MPI_DOUBLE, send_data_to_top, 2 * N, MPI_DOUBLE, 0, new_comm);
            if (myrank == leader_rank)
            {
                if ((myrank / px) % 2 == 0)
                {
                    MPI_Send(send_data_to_top, 2 * N * px, MPI_DOUBLE, myrank - px, tag, MPI_COMM_WORLD);

                    MPI_Recv(receive_data_from_top, 2 * N * px, MPI_DOUBLE, myrank - px, tag, MPI_COMM_WORLD, &status);
                }
                else
                {
                    MPI_Recv(receive_data_from_top, 2 * N * px, MPI_DOUBLE, myrank - px, tag, MPI_COMM_WORLD, &status);
                    MPI_Send(send_data_to_top, 2 * N * px, MPI_DOUBLE, myrank - px, tag, MPI_COMM_WORLD);
                }
            }
            MPI_Scatter(receive_data_from_top, 2 * N, MPI_DOUBLE, top, 2 * N, MPI_DOUBLE, 0, new_comm);
        }

        // bottom
        if (x != py - 1)
        {
            for( k = 0; k < st; k++)
            {
                for( i = 0; i < N; i++)
                {
                    send_bottom_data_to_leader[k * N + i] = data[N - k - 1][i];
                }
            }
            MPI_Gather(send_bottom_data_to_leader, 2 * N, MPI_DOUBLE, send_data_to_bottom, 2 * N, MPI_DOUBLE, 0, new_comm);
            if (myrank == leader_rank)
            {
                if ((myrank / px) % 2 == 0)
                {
                    MPI_Send(send_data_to_bottom, 2 * N * px, MPI_DOUBLE, myrank + px, tag, MPI_COMM_WORLD);

                    MPI_Recv(receive_data_from_bottom, 2 * N * px, MPI_DOUBLE, myrank + px, tag, MPI_COMM_WORLD, &status);
                }
                else
                {
                    MPI_Recv(receive_data_from_bottom, 2 * N * px, MPI_DOUBLE, myrank + px, tag, MPI_COMM_WORLD, &status);
                    MPI_Send(send_data_to_bottom, 2 * N * px, MPI_DOUBLE, myrank + px, tag, MPI_COMM_WORLD);
                }
            }
            MPI_Scatter(receive_data_from_bottom, 2 * N, MPI_DOUBLE, bottom, 2 * N, MPI_DOUBLE, 0, new_comm);
        }

        // left
        if (y != 0)
        {
            for( k = 0; k < st; k++)
            {
                for( i = 0; i < N; i++)
                {
                    send_data_to_left[k * N + i] = data[i][k];
                }
            }
            if (myrank % 2 == 0)
            {
                MPI_Send(send_data_to_left, 2 * N, MPI_DOUBLE, myrank - 1, tag, MPI_COMM_WORLD);
                MPI_Recv(right, 2 * N, MPI_DOUBLE, myrank - 1, tag, MPI_COMM_WORLD, &status);
            }
            else
            {
                MPI_Recv(right, 2 * N, MPI_DOUBLE, myrank - 1, tag, MPI_COMM_WORLD, &status);
                MPI_Send(send_data_to_left, 2 * N, MPI_DOUBLE, myrank - 1, tag, MPI_COMM_WORLD);
            }
        }

        // right
        if (y != px - 1)
        {
            for( k = 0; k < st; k++)
            {
                for( i = 0; i < N; i++)
                {
                    send_data_to_right[k * N + i] = data[i][N - k - 1];
                }
            }
            if (myrank % 2 == 0)
            {
                MPI_Send(send_data_to_right, 2 * N, MPI_DOUBLE, myrank + 1, tag, MPI_COMM_WORLD);
                MPI_Recv(left, 2 * N, MPI_DOUBLE, myrank + 1, tag, MPI_COMM_WORLD, &status);
            }
            else
            {
                MPI_Recv(left, 2 * N, MPI_DOUBLE, myrank + 1, tag, MPI_COMM_WORLD, &status);
                MPI_Send(send_data_to_right, 2 * N, MPI_DOUBLE, myrank + 1, tag, MPI_COMM_WORLD);
            }
        }

        double a1, a2, a3, a4, l;
        // Loop below checks whether the point is on the boundary or not
        for( i = 0; i < N; i++)
        {
            for( j = 0; j < N; j++)
            {
                l = 1;
                for( k = 0; k < st; k++)
                {
                    l += 4;

                    // top
                    if (i - 1 - k < 0)
                    {
                        if (x != 0)
                        {
                            // a1 = top[[k - i][j]];
                            a1 = top[N * k + j];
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
                            // a2 = right[k - j][i];
                            a2 = right[N * k + i];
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
                            // a3 = bottom[i + 1 + k - N][j];
                            a3 = bottom[N * k + j];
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
                            // a4 = left[j + 1 + k - N][i];
                            a4 = left[N * k + i];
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
                    if (!k)
                        outdata[i][j] = 0.0;
                    outdata[i][j] += a1 + a2 + a3 + a4;
                }
                outdata[i][j] += data[i][j];
                outdata[i][j] /= l;
            }
        }
        // Update the data array with the new values
        for( i = 0; i < N; i++)
        {
            for( j = 0; j < N; j++)
                data[i][j] = outdata[i][j];
        }
    }
    long double dt2 = MPI_Wtime() - starttime2;

    MPI_Reduce(&dt2, &max_time2, 1, MPI_LONG_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
    if (myrank == 0)
        printf("Time with leader= %Lf\n", max_time2);
    // printf("%f %f\n",data[N-1][0], data[N-1][0]);
    MPI_Finalize();
    return 0;
}
