#!/usr/bin/env bash

make

num1=$1
num2=$2

p=$(($num1+$num2))
m=$(($num1-$num2))

echo $p > answer.txt
echo $m >> answer.txt

output=$(echo "$num1 $num2" | ./w3)
echo "$output" > output.txt

difference=$(diff "answer.txt" "output.txt")
echo $difference > result.txt

make clean
