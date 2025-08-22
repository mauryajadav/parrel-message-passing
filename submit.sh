#!/bin/bash
#PBS -N test
#PBS -q small
#PBS -l nodes=2:ppn=8
#PBS -l walltime=00:05:00
#PBS -o out.txt

cd $PBS_O_WORKDIR

source /opt/software/intel/initpaths intel64
export I_MPI_FABRICS=shm:dapl

mpirun -np 16 -ppn 8 ./src 8 16777216 10 101
