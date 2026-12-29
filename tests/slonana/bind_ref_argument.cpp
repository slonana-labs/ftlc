#include <sys/socket.h>
#include <netinet/in.h>
#include <functional>
#include <cstdio>
int g(int a){return a+1;}
int h(int& sock){ struct sockaddr_in addr = {}; return bind(sock, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)); }
int main(){ int s=-1; int& r = s; auto q = std::bind(g, 1); printf("%d %d %d\n", h(s), q(), h(r)); }
