#!/bin/bash

while true
do
pkill -f "^.Athena$"
pkill -f "ProcessAlive.sh"
pkill -f "^.Medusa$"
pkill -f "gnome-terminal"
pkill -f "grsim"
# gnome-terminal --disable-factory -- ./Athena
./Athena
done
