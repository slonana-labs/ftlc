#include <sys/wait.h>
#include <unistd.h>
#include <cstdio>
#include <cstring>
int main() {
  pid_t pid = fork();
  if (pid == 0) _exit(7);
  siginfo_t info; std::memset(&info, 0, sizeof(info));
  int a = ::waitid(P_PID, static_cast<id_t>(pid), &info, WEXITED | WNOWAIT);
  int st = 0; pid_t w = waitpid(pid, &st, 0);
  printf("%d %d %d %d\n", a, info.si_pid == pid, info.si_status, w == pid);
}
