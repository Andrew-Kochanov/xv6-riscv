#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/procinfo.h"

void
print_state(int state)
{
  switch (state) {
  case 0: printf("UNUSED "); break;
  case 1: printf("USED   "); break;
  case 2: printf("SLEEP  "); break;
  case 3: printf("RUNNAB "); break;
  case 4: printf("RUN    "); break;
  case 5: printf("ZOMBIE "); break;
  default: printf("?      "); break;
  }
}

int
main(int argc, char *argv[])
{
  int lim = 16;
  struct procinfo *buf;
  int n;

  while (1) {
    buf = (struct procinfo*)malloc(lim * sizeof(struct procinfo));
    if (buf == 0) {
      printf("ps: malloc failed\n");
      exit(1);
    }

    n = ps_listinfo(buf, lim);

    if (n < 0) {
      printf("ps: ps_listinfo error\n");
      free(buf);
      exit(1);
    }

    if (n <= lim) {
      printf("PID\tNAME\t\tSTATE\tPPID\n");
      for (int i = 0; i < n; i++) {
        printf("%d\t%s\t\t", buf[i].pid, buf[i].name);
        print_state(buf[i].state);
        printf("\t%d\n", buf[i].ppid);
      }
      free(buf);
      exit(0);
    }

    free(buf);
    lim = n + 8;
}
}