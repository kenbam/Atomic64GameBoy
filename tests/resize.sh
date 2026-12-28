#!/bin/bash
# A gopher64 script that starts the game and changes the size of the picture COUNT times: resize.sh COUNT > FILE
# With 301 the last picture must be 640x480, else presses got lost. e must have moved on from d.
echo "wait 90"; echo "press A 3 20"; echo "wait 300"; echo "shot a"
for ((i = 1; i <= $1; i++)); do echo "press RT 4 8"; [ $i = $(($1 / 2)) ] && printf 'wait 30\nshot b\n'; done
printf 'wait 60\nshot c\nwait 60\nshot d\nwait 60\nshot e\nquit\n'
