savedcmd_/home/ivan/Desktop/fortune/fortune.mod := printf '%s\n'   fortune.o | awk '!x[$$0]++ { print("/home/ivan/Desktop/fortune/"$$0) }' > /home/ivan/Desktop/fortune/fortune.mod
