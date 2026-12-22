# t.sh "cmd;cmd" delay name
echo "$1" | tr ';' '\n' > /tmp/simfifo; sleep $2; bash /home/claude/shot.sh $3
