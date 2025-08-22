#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <mpi.h>

// #pragma prutor-mpi-args: -np 12 -ppn 6
// #pragma prutor-mpi-sysargs: 4 262144 10 1 5

int main(int argc, char **argv)
{
    int myrank, P;
    MPI_Init(&argc, &argv);
    MPI_Comm_size(MPI_COMM_WORLD, &P);
    MPI_Comm_rank(MPI_COMM_WORLD, &myrank);
    MPI_Request request;
    MPI_Status status;
    long double starttime, max_time;

    // export TMPDIR=/tmp
    // mpic++ -o stencil stencil.cpp
    // mpirun --hostfile hostfile -np P ./stencil py N timestep seed stencil
    int py = atoi(argv[1]), px = (P / py);
    int N = sqrt(atoi(argv[2]));
    int timestep = atoi(argv[3]);
    int seed = atoi(argv[4]);
    int stencil = atoi(argv[5]);

    int st = (stencil - 1) / 4;
    int x = myrank / px, y = myrank % px;
    double data[N][N];
    starttime = MPI_Wtime();
    for (int i = 0; i < N; i++)
    {
        for (int j = 0; j < N; j++)
        {
            srand(seed * (myrank + 10));
            data[i][j] = abs(rand() + (i * rand() + j * myrank)) / 100;
            // data[i][j] = 1;
        }
    }
    // Main Loop where each timestep is run
    for (int leader = 0; leader < 2; leader++)
    {
        // printf("starrt");
        for (int nts = 0; nts < timestep; nts++)
        {
            int tag = nts * 100;

            char buffer1[N * sizeof(double) * px], buffer2[N * sizeof(double) * px], buffer3[N * sizeof(double) * px], buffer4[N * sizeof(double) * px];
            double top[st][N], bottom[st][N], left[st][N], right[st][N];
            double tople[st][N * px], bottomle[st][N * px], leftle[st][N * px], rightle[st][N * px];
            char rleadbuffer1[N * sizeof(double) * px], sleadbuffer1[N * sizeof(double) * px], rleadbuffer4[N * sizeof(double) * px], sleadbuffer4[N * sizeof(double) * px];
            char rbuffer1[N * sizeof(double) * px], rbuffer2[N * sizeof(double) * px], rbuffer3[N * sizeof(double) * px], rbuffer4[N * sizeof(double) * px];
            double send_data_to_top[st][N * px], receive_data_from_top[st][N * px], send_data_to_bottom[st][N * px], receive_data_from_bottom[st][N * px];
            int position;
            int leaderrank = myrank / px;
            leaderrank *= px;
            // printf(" %d ", leaderrank);

            int ranks[px], ii = 0, jj = -1;
            for (ii = (myrank / px) * px; ii < ((myrank / px) + 1) * px; ii++)
            {
                ranks[++jj] = ii;
            }
            MPI_Group g_group;
            MPI_Comm_group(MPI_COMM_WORLD, &g_group);

            MPI_Group new_group;
            MPI_Group_incl(g_group, px, ranks, &new_group);

            MPI_Comm new_comm;
            MPI_Comm_create_group(MPI_COMM_WORLD, new_group, myrank / px, &new_comm);
            int new_size, new_rank;
            MPI_Comm_size(new_comm, &new_size);
            MPI_Comm_rank(new_comm, &new_rank);
            // printf("Old rank %d, new rank %d", myrank, new_rank);

            //  top
            if (leader == 0)
            {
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
                }
            }
            if (leader == 1)
            {
                if (x != 0)
                {
                    for (int k = 0; k < st; k++)
                    {
                        MPI_Gather(data[k], N, MPI_DOUBLE, send_data_to_top[k], N, MPI_DOUBLE, 0, new_comm);
                        if (new_rank == 0)
                        {
                            MPI_Send(send_data_to_top[k], N * px, MPI_DOUBLE, myrank - px, k + tag, MPI_COMM_WORLD);
                        }
                    }

                    for (int k = 0; k < st; k++)
                    {
                        if (new_rank == 0)
                        {
                            MPI_Recv(receive_data_from_top[k], N * px, MPI_DOUBLE, myrank - px, k + tag, MPI_COMM_WORLD, &status);
                        }
                        MPI_Scatter(receive_data_from_top[k], N, MPI_DOUBLE, top[k], N, MPI_DOUBLE, 0, new_comm);
                        // for (int i = 0; i < N; i++)
                        // {
                        //     printf(" t%.f,%.f ", top[k][i], data[N-k-1][i]);
                        // }
                    }
                }
            }

            // bottom
            if (leader == 1)
            {
                if (x != py - 1)
                {
                    for (int k = 0; k < st; k++)
                    {
                        MPI_Gather(data[N - k - 1], N, MPI_DOUBLE, send_data_to_bottom[k], N, MPI_DOUBLE, 0, new_comm);
                        if (new_rank == 0)
                        {
                            MPI_Send(send_data_to_bottom[k], N * px, MPI_DOUBLE, myrank + px, k + tag, MPI_COMM_WORLD);
                        }
                    }

                    for (int k = 0; k < st; k++)
                    {
                        if (new_rank == 0)
                        {
                            MPI_Recv(receive_data_from_bottom[k], N * px, MPI_DOUBLE, myrank + px, k + tag, MPI_COMM_WORLD, &status);
                        }
                        MPI_Scatter(receive_data_from_bottom[k], N, MPI_DOUBLE, bottom[k], N, MPI_DOUBLE, 0, new_comm);
                        // for (int i = 0; i < N; i++)
                        // {
                        //     printf(" b%.f,%.f ", bottom[k][i], data[k][i]);
                        // }
                    }
                }
            }

            if (leader == 0)
            {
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

                for (int k = 0; k < st; k++)
                {
                    position = 0;
                    MPI_Recv(rbuffer3, N * sizeof(double), MPI_PACKED, myrank - 1, k + tag, MPI_COMM_WORLD, &status);
                    for (int i = 0; i < N; i++)
                    {
                        MPI_Unpack(rbuffer3, N * sizeof(double), &position, &right[k][i], 1, MPI_DOUBLE, MPI_COMM_WORLD);
                    }
                }
            }

            // right
            if (y != px - 1)
            {
                for (int k = 0; k < st; k++)
                {
                    position = 0;
                    for (int i = 0; i < N; i++)
                    {
                        MPI_Pack(&data[i][N - k - 1], 1, MPI_DOUBLE, buffer2, N * sizeof(double), &position, MPI_COMM_WORLD);
                    }
                    MPI_Send(buffer2, position, MPI_PACKED, myrank + 1, k + tag, MPI_COMM_WORLD);
                }

                for (int k = 0; k < st; k++)
                {
                    position = 0;
                    MPI_Recv(rbuffer2, N * sizeof(double), MPI_PACKED, myrank + 1, k + tag, MPI_COMM_WORLD, &status);
                    for (int i = 0; i < N; i++)
                    {
                        MPI_Unpack(rbuffer2, N * sizeof(double), &position, &left[k][i], 1, MPI_DOUBLE, MPI_COMM_WORLD);
                        // printf(" l%f ",left[k][i]);
                    }
                }
            }

            double outdata[N][N];
            double a1, a2, a3, a4, l;
            // Loop below checks whether the point is on the boundary or not
            for (int i = 0; i < N; i++)
            {
                for (int j = 0; j < N; j++)
                {
                    l = 1;
                    outdata[i][j] = 0;
                    for (int k = 0; k < st; k++)
                    {
                        l += 4;

                        // top
                        if (i - 1 - k < 0)
                        {
                            if (x != 0)
                            {
                                a1 = top[k - i][j];
                                // if (a1 != 1.0)
                                // {
                                //     printf(" t%d,%d ", i, j);
                                // }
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
                                // if (a2 != 1.0)
                                // {
                                //     printf(" l%d,%d ", i, j);
                                // }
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
                                // if (a3 != 1.0)
                                // {
                                //     printf(" b%d,%d ", i, j);
                                // }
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
                                // if (a4 != 1.0)
                                // {
                                //     printf(" r%d,%d ", i, j);
                                // }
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
                    // if (myrank == 0)
                    {
                        // printf(" %.f,%.f,%.f,%.f=%.f ", a1, a2, a3, a4, l - 1);
                    }
                }
            }
            // Update the data array with the new values
            for (int i = 0; i < N; i++)
            {
                for (int j = 0; j < N; j++)
                    data[i][j] = outdata[i][j];
            }
            // if (myrank == 0)
            // {
            // for (int i = 0; i < N; i++)
            // {
            //     for (int j = 0; j < N; j++)
            //     {
            //         printf("%d = %f ", myrank, outdata[i][j]);
            //     }
            //     printf("\n");
            // }
            // printf("\n");
            // }
        }
        long double dt = MPI_Wtime() - starttime;
        // printf("rank=%d time=%Lf \n", myrank, dt);

        MPI_Reduce(&dt, &max_time, 1, MPI_LONG_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
        if (myrank == 0)
        {
            printf("leader=%d Max_Time= %Lf\n", leader, max_time);
        }
    }

    MPI_Finalize();
    return 0;
}
