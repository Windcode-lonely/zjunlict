#!/bin/bash

# -----------a simple version
# while true
# do
# gnome-terminal --disable-factory -- ./Medusa
# done

# -----------a correct version
while true
do
  if ! pgrep -x Medusa > /dev/null; then
    gnome-terminal --class=AkiyamaMedusa -- bash -c 'exec ./Medusa' &
    sleep 0.5
    # 用 class 找，不用 pid
    win_id=$(xdotool search --onlyvisible --class AkiyamaMedusa | tail -1)
    xdotool windowminimize $win_id
  fi

  sleep 1
done