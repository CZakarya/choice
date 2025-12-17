#!/usr/bin/env bash

# A rough example of using Choice with TMUX. Could use some polish.

# create a new tmux session named "piles" and set up three side-by-side panes
session="piles"
tmux new-session -d -s "$session" -n main

# split into three vertical panes: left | center | right
tmux split-window -h -t "$session:0.0"
tmux split-window -h -t "$session:0.0"

tmux select-layout -t "$session" even-horizontal

tmux send-keys -t "$session:0.0" "watch -n 1 cat pile1" C-m # left pane

tmux send-keys -t "$session:0.1" "choice -cf -i input pile1 pile2" C-m # center pane

tmux send-keys -t "$session:0.2" "watch -n 1 cat pile2" C-m # right pane

tmux attach-session -t "$session"
