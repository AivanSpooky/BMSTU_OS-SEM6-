savedcmd_/home/ivan/Desktop/VFS/myfs.mod := printf '%s\n'   myfs.o | awk '!x[$$0]++ { print("/home/ivan/Desktop/VFS/"$$0) }' > /home/ivan/Desktop/VFS/myfs.mod
