cd /home/claude/sim && bash /home/claude/simmake.sh cataclysm-tiles > /home/claude/build2.log 2>&1
grep "error:" /home/claude/build2.log | head
g++ -fuse-ld=lld -rdynamic -o simcdda obj/tiles/*.o $(find obj/tiles/third-party obj/tiles/*/ -name "*.o" | sort -u) /home/claude/simstub/sim.o -lSDL2 -lSDL2_ttf -lSDL2_image -lz -lpthread -ldl 2>&1 | grep -E "error|undefined" | sort -u | head
ls -la simcdda
