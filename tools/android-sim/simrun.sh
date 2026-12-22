# usage: simrun.sh W H
export SIM_W=$1 SIM_H=$2 SIM_DIR=/home/claude/simrun SIM_FIFO=/tmp/simfifo DISPLAY=:77 LANG=C.UTF-8 SDL_VIDEODRIVER=x11 SDL_RENDER_DRIVER=software
pkill simcdda; pkill Xvfb; sleep 1; rm -f $SIM_FIFO; mkfifo $SIM_FIFO
nohup Xvfb :77 -screen 0 $1x$2x24 >/dev/null 2>&1 & sleep 2
cd $SIM_DIR && nohup /home/claude/sim/simcdda > /tmp/sim.log 2>&1 &
sleep 1
