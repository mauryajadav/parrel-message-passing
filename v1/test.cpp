#include <iostream>
#include <vector>
#include <mpi.h>
using namespace std;

int main(int argc, char **argv)
{
    int myrank = 0, P = 9;

    MPI_Init(&argc, &argv);
    MPI_Comm_size(MPI_COMM_WORLD, &P);
    MPI_Comm_rank(MPI_COMM_WORLD, &myrank);
    MPI_Request request;
    MPI_Status status;
    // long double st = MPI_Wtime();
    int px = 3, py = 3;
    int seed = 1, stencil = 5;
    int N = 4;

    int x = myrank / py, y = myrank % py;
    double data[N][N];
    for (int i = 0; i < N; i++)
    {
        for (int j = 0; j < N; j++)
        {
            // srand(seed * (myrank + 10));
            // data[i][j] = abs(rand() + (i * rand() + j * myrank)) / 100;
            data[i][j] = i + j + 1;
        }
    }

    char buffer1[N*sizeof(double)], buffer2[N*sizeof(double)], buffer3[N*sizeof(double)], buffer4[N*sizeof(double)];
    double top[N], bottom[N], left[N], right[N];
    char rbuffer1[N*sizeof(double)], rbuffer2[N*sizeof(double)], rbuffer3[N*sizeof(double)], rbuffer4[N*sizeof(double)];
    int position = 0;


    if (myrank==0)
    {
        for (int i = 0; i < N; i++)
        {
            MPI_Pack(&data[i][0], 1, MPI_DOUBLE, buffer2,N*sizeof(double), &position, MPI_COMM_WORLD);
        }
        MPI_Send(buffer2, position, MPI_PACKED, myrank + py, 0, MPI_COMM_WORLD);
    }



    if(myrank==3)
    {
    double arr[N];
        MPI_Recv(buffer1, N*sizeof(double), MPI_PACKED, myrank-py, MPI_ANY_TAG, MPI_COMM_WORLD, &status);
        for (int i = 0; i < N; i++)
        {
            MPI_Unpack(buffer1, N*sizeof(double), &position, &arr[i], 1, MPI_DOUBLE, MPI_COMM_WORLD);
            cout << arr[i] << endl;
        }
    }

    MPI_Finalize();
    return 0;
}
