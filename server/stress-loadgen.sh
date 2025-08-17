#!/bin/bash

if [ "$#" -ne 3 ]; then
    echo "Usage: $0 <number_of_clients> <server_ip> <server_port>"
    exit 1
fi

NUM_CLIENTS=$1
SERVER_IP=$2
SERVER_PORT=$3
gcc stress-client.c -o client

if [ $? -ne 0 ]; then
    echo "Compilation of client.c failed"
    exit 1
fi

echo "Starting $NUM_CLIENTS clients to connect to $SERVER_IP:$SERVER_PORT"

# Clear or create the time.txt file
> time.txt

start=`date +%s%3N`

for ((i = 1; i <= $NUM_CLIENTS; i++)); do
    echo "Starting client #$i"
    # Using a subshell with flock to prevent concurrent writes
    (
        response=$(./client $SERVER_IP $SERVER_PORT $i | grep "Response Time")
        flock -x 200  # Acquire an exclusive lock
        echo "$response"
        echo "$response" | cut -d ' ' -f 3 >> time.txt
    ) 200>time.lock &
done

wait

end=`date +%s%3N`
elapsed=$(echo "($end - $start)" | bc)

echo "All clients have finished."
echo "Time spent: $elapsed ms"

# Calculate min, max, and average response times
min=$(awk 'NR == 1 || $1 < min {min = $1} END {print min}' time.txt)
max=$(awk 'NR == 1 || $1 > max {max = $1} END {print max}' time.txt)
avg=$(awk '{sum += $1} END {if (NR > 0) print sum / NR}' time.txt)

echo "Minimum response time: $min ms"
echo "Average response time: $avg ms"
echo "Maximum response time: $max ms"
