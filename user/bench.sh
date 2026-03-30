#!/usr/bin/env bash

if [ -z "$1" ]; then echo "Error: Matrix size not provided." && exit 1; fi
if [ -z "$2" ]; then echo "Error: Number of iterations not provided." && exit 1; fi
if [ -z "$3" ]; then echo "Error: Demand paging mode not provided." && exit 1; fi

printf "Installing paging module\n"
sudo insmod paging.ko demand_paging="$3"

ITER=$2
MMAP_INTERV=()
MULT_INTERV=()

echo "Running ./dense_mm $1 (10 times)"
for i in $(seq 1 "$ITER")
do
    readarray -t lines < <(sudo ./dense_mm "$1")

    PRE_MMAP=$(echo "${lines[0]}" | cut -d: -f2)
    POST_MMAP=$(echo "${lines[1]}" | cut -d: -f2)
    MMAP_INTERV+=("$(echo "scale=6; $POST_MMAP - $PRE_MMAP" | bc)")

    PRE_MULT=$(echo "${lines[2]}" | cut -d: -f2)
    POST_MULT=$(echo "${lines[3]}" | cut -d: -f2)
    MULT_INTERV+=("$(echo "scale=6; $POST_MULT - $PRE_MULT" | bc)")
done

printf "Removing paging module\n"
sudo rmmod paging.ko

MAX_MMAP=$(printf "%s\n" "${MMAP_INTERV[@]}" | sort -nr | head -n1)
MIN_MMAP=$(printf "%s\n" "${MMAP_INTERV[@]}" | sort -nr | tail -n1)
MEDIAN_MMAP=$(printf "%s\n" "${MMAP_INTERV[@]}" | sort -nr | awk "NR==$((ITER / 2))")
SUM_MMAP=$(echo "scale=6;" "${MMAP_INTERV[@]/%/+}" "0" | bc)
MEAN_MMAP=$(echo "scale=6; $SUM_MMAP / $ITER" | bc)

VAR="0"
for i in $(seq 0 $((ITER-1)))
do
    VAR=$(echo "scale=6; $VAR + (" "${MMAP_INTERV[i]}" "- $MEAN_MMAP)^2" | bc)
done
STDDEV_MMAP=$(echo "scale=6; sqrt($VAR/$ITER)" | bc)

printf "MMAP STATS\n"
printf "%10s" "MAX"
printf "%10s" "MIN"
printf "%10s" "MEDIAN"
printf "%10s" "MEAN"
printf "%10s" "STD DEV"
printf "\n"

printf "%10s" "$MAX_MMAP"
printf "%10s" "$MIN_MMAP"
printf "%10s" "$MEDIAN_MMAP"
printf "%10s" "$MEAN_MMAP"
printf "%10s" "$STDDEV_MMAP"
printf "\n\n"

MAX_MULT=$(printf "%s\n" "${MULT_INTERV[@]}" | sort -nr | head -n1)
MIN_MULT=$(printf "%s\n" "${MULT_INTERV[@]}" | sort -nr | tail -n1)
MEDIAN_MULT=$(printf "%s\n" "${MULT_INTERV[@]}" | sort -nr | awk "NR==$((ITER / 2))")
SUM_MULT=$(echo "scale=6;" "${MULT_INTERV[@]/%/+}" "0" | bc)
MEAN_MULT=$(echo "scale=6; $SUM_MULT / $ITER" | bc)

VAR="0"
for i in $(seq 0 $((ITER-1)))
do
    VAR=$(echo "scale=6; $VAR + (" "${MULT_INTERV[i]}" "- $MEAN_MULT)^2" | bc)
done
STDDEV_MULT=$(echo "scale=6; sqrt($VAR/$ITER)" | bc)

printf "MULT STATS\n"
printf "%10s" "MAX"
printf "%10s" "MIN"
printf "%10s" "MEDIAN"
printf "%10s" "MEAN"
printf "%10s" "STD DEV"
printf "\n"

printf "%10s" "$MAX_MULT"
printf "%10s" "$MIN_MULT"
printf "%10s" "$MEDIAN_MULT"
printf "%10s" "$MEAN_MULT"
printf "%10s" "$STDDEV_MULT"
printf "\n\n"
