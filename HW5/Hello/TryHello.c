#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/ioctl.h>

#define ERR(s) err(s,__FILE__,__LINE__)

static void err(char *s, char *file, int line) {
  fprintf(stderr,"%s:%d: %s\n",file,line,s);
  exit(1);
}

int main() {
  int fd=open("/dev/Hello",O_RDWR);
  const char separators[]=" :;,\t\n";
  if (fd<0)
    ERR("open() failed");
  if (ioctl(fd,0,sizeof(separators)-1))
    ERR("ioctl() for separators failed");
  if (write(fd,separators,sizeof(separators)-1)!=sizeof(separators)-1)
    ERR("write() of separators failed");
  enum { size=5 };
  char buf[size+1];
  for (int len; (len=read(fd,buf,size))>=0;) {
    if (len==0)
      printf("\n");
    else {
      buf[len]=0;
      printf("%s",buf);
    }
  }
  close(fd);
  return 0;
}
