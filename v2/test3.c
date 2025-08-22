#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include "mpi.h"

// #pragma prutor-mpi-args: -np 8 -ppn 4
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

    int Nx = N / py, Ny = N / px;

    double data[Nx][Ny];
    double outdata[Nx][Ny];
    int i, j, k, nts;
    for (i = 0; i < Nx; i++)
    {
        for (j = 0; j < Ny; j++)
        {
            srand(seed * (myrank + 10));
            data[i][j] = abs(rand() + (i * rand() + j * myrank));
            // data[i][j] = i + j;
        }
    }

    starttime = MPI_Wtime();
    // Main Loop where each timestep is run
    for( nts = 0; nts < timestep; nts++)
    {
        int tag = nts * 100;

        // send

        double top[2 * Ny], bottom[2 * Ny], left[2 * Nx], right[2 * Nx];

        double send_data_to_top[2 * Ny];
        double send_data_to_bottom[2 * Ny];
        double send_data_to_right[2 * Nx];
        double send_data_to_left[2 * Nx];

        // double recv_data_from_top[2 * N];
        // double recv_data_from_bottom[2 * N];
        // double recv_data_from_right[2 * N];
        // double recv_data_from_left[2 * N];

        //  top
        if (x != 0)
        {

            for( k = 0; k < st; k++)
            {
                for( i = 0; i < Ny; i++)
                {
                    send_data_to_top[k * Ny + i] = data[k][i];
                }
            }
            MPI_Send(send_data_to_top, 2 * Ny, MPI_DOUBLE, myrank - px, tag, MPI_COMM_WORLD);

            MPI_Recv(top, 2 * Ny, MPI_DOUBLE, myrank - px, tag, MPI_COMM_WORLD, &status);
        }

        // bottom
        if (x != py - 1)
        {
            for( k = 0; k < st; k++)
            {
                for( i = 0; i < Ny; i++)
                {
                    send_data_to_bottom[k * Ny + i] = data[Nx - k - 1][i];
                }
            }
            MPI_Send(send_data_to_bottom, 2 * Ny, MPI_DOUBLE, myrank + px, tag, MPI_COMM_WORLD);
            MPI_Recv(bottom, 2 * Ny, MPI_DOUBLE, myrank + px, tag, MPI_COMM_WORLD, &status);
        }

        // left
        if (y != 0)
        {
            for( k = 0; k < st; k++)
            {
                for( i = 0; i < Nx; i++)
                {
                    send_data_to_left[k * Nx + i] = data[i][k];
                }
            }
            MPI_Send(send_data_to_left, 2 * Nx, MPI_DOUBLE, myrank - 1, tag, MPI_COMM_WORLD);
            MPI_Recv(right, 2 * Nx, MPI_DOUBLE, myrank - 1, tag, MPI_COMM_WORLD, &status);
        }

        // right
        if (y != px - 1)
        {
            for( k = 0; k < st; k++)
            {
                for( i = 0; i < Nx; i++)
                {
                    send_data_to_right[k * Nx + i] = data[i][Ny - k - 1];
                }
            }
            MPI_Send(send_data_to_right, 2 * Nx, MPI_DOUBLE, myrank + 1, tag, MPI_COMM_WORLD);
            MPI_Recv(left, 2 * Nx, MPI_DOUBLE, myrank + 1, tag, MPI_COMM_WORLD, &status);
        }

        double a1, a2, a3, a4, l;
        // Loop below checks whether the point is on the boundary or not
        for( i = 0; i < Nx; i++)
        {
            for( j = 0; j < Ny; j++)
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
                            a1 = top[Ny * k + j];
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
                            a2 = right[Nx * k + i];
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
                    if (i + 1 + k >= Nx)
                    {
                        if (x != py - 1)
                        {
                            // a3 = bottom[i + 1 + k - N][j];
                            a3 = bottom[Ny * k + j];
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
                    if (j + 1 + k >= Ny)
                    {
                        if (y != px - 1)
                        {
                            // a4 = left[j + 1 + k - N][i];
                            a4 = left[Nx * k + i];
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
        for( i = 0; i < Nx; i++)
        {
            for( j = 0; j < Ny; j++)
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

    for( i = 0; i < Nx; i++)
    {
        for( j = 0; j < Ny; j++)
        {
            srand(seed * (myrank + 10));
            data[i][j] = abs(rand() + (i * rand() + j * myrank));
            // data[i][j] = 24;
        }
    }

    starttime2 = MPI_Wtime();
    for( nts = 0; nts < timestep; nts++)
    {
        int tag = nts * 100;

        double top[2 * Ny], bottom[2 * Ny], left[2 * Nx], right[2 * Nx];

        // send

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

        double send_data_to_top[2 * Ny * px];
        double receive_data_from_top[2 * Ny * px];
        double send_data_to_bottom[2 * Ny * px];
        double receive_data_from_bottom[2 * Ny * px];

        double send_data_to_right[2 * Nx];
        double send_data_to_left[2 * Nx];

        double send_top_data_to_leader[2 * Ny];
        double send_bottom_data_to_leader[2 * Ny];
        //  top
        if (x != 0)
        {
            for( k = 0; k < st; k++)
            {
                for( i = 0; i < Ny; i++)
                {
                    send_top_data_to_leader[k * Ny + i] = data[k][i];
                }
            }

            MPI_Gather(send_top_data_to_leader, 2 * Ny, MPI_DOUBLE, send_data_to_top, 2 * Ny, MPI_DOUBLE, 0, new_comm);
            if (myrank == leader_rank)
                MPI_Send(send_data_to_top, 2 * Ny * px, MPI_DOUBLE, myrank - px, tag, MPI_COMM_WORLD);

            if (myrank == leader_rank)
                MPI_Recv(receive_data_from_top, 2 * Ny * px, MPI_DOUBLE, myrank - px, tag, MPI_COMM_WORLD, &status);
            MPI_Scatter(receive_data_from_top, 2 * Ny, MPI_DOUBLE, top, 2 * Ny, MPI_DOUBLE, 0, new_comm);
        }

        // bottom
        if (x != py - 1)
        {
            for( k = 0; k < st; k++)
            {
                for( i = 0; i < Ny; i++)
                {
                    send_bottom_data_to_leader[k * Ny + i] = data[Nx - k - 1][i];
                }
            }
            MPI_Gather(send_bottom_data_to_leader, 2 * Ny, MPI_DOUBLE, send_data_to_bottom, 2 * Ny, MPI_DOUBLE, 0, new_comm);
            if (myrank == leader_rank)
                MPI_Send(send_data_to_bottom, 2 * Ny * px, MPI_DOUBLE, myrank + px, tag, MPI_COMM_WORLD);

            if (myrank == leader_rank)
                MPI_Recv(receive_data_from_bottom, 2 * Ny * px, MPI_DOUBLE, myrank + px, tag, MPI_COMM_WORLD, &status);
            MPI_Scatter(receive_data_from_bottom, 2 * Ny, MPI_DOUBLE, bottom, 2 * Ny, MPI_DOUBLE, 0, new_comm);
        }

        // left
        if (y != 0)
        {
            for( k = 0; k < st; k++)
            {
                for( i = 0; i < Nx; i++)
                {
                    send_data_to_left[k * Nx + i] = data[i][k];
                }
            }
            MPI_Send(send_data_to_left, 2 * Nx, MPI_DOUBLE, myrank - 1, tag, MPI_COMM_WORLD);
            MPI_Recv(right, 2 * Nx, MPI_DOUBLE, myrank - 1, tag, MPI_COMM_WORLD, &status);
        }

        // right
        if (y != px - 1)
        {
            for( k = 0; k < st; k++)
            {
                for( i = 0; i < Nx; i++)
                {
                    send_data_to_right[k * Nx + i] = data[i][Ny - k - 1];
                }
            }
            MPI_Send(send_data_to_right, 2 * Nx, MPI_DOUBLE, myrank + 1, tag, MPI_COMM_WORLD);
            MPI_Recv(left, 2 * Nx, MPI_DOUBLE, myrank + 1, tag, MPI_COMM_WORLD, &status);
        }

        double a1, a2, a3, a4, l;
        // Loop below checks whether the point is on the boundary or not
        for( i = 0; i < Nx; i++)
        {
            for( j = 0; j < Ny; j++)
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
                            a1 = top[Ny * k + j];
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
                            a2 = right[Nx * k + i];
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
                    if (i + 1 + k >= Nx)
                    {
                        if (x != py - 1)
                        {
                            // a3 = bottom[i + 1 + k - N][j];
                            a3 = bottom[Ny * k + j];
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
                    if (j + 1 + k >= Ny)
                    {
                        if (y != px - 1)
                        {
                            // a4 = left[j + 1 + k - N][i];
                            a4 = left[Nx * k + i];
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
        for( i = 0; i < Nx; i++)
        {
            for( j = 0; j < Ny; j++)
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
