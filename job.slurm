#!/bin/bash
#SBATCH --job-name=lbm_sim
#SBATCH --output=logs/%x_%j.out
#SBATCH --error=logs/%x_%j.err
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=1
#SBATCH --mem=2G
#SBATCH --time=00:30:00
#SBATCH --partition=std

# make submit compila il programma e crea logs/ prima di inviare il job.
set -e

# Ogni job ha una cartella propria per non sovrascrivere i risultati degli altri.
run="logs/job_$SLURM_JOB_ID"
mkdir -p "$run/input"
cp input/parameters.in "$run/input/"
cp simulazione "$run/"
cd "$run"
./simulazione
