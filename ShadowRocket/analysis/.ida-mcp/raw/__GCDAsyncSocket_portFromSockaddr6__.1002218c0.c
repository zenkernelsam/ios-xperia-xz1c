// +[GCDAsyncSocket portFromSockaddr6:] @ 0x1002218c0 size=0x10
unsigned __int16 __cdecl +[GCDAsyncSocket portFromSockaddr6:](id a1, SEL a2, const sockaddr_in6 *a3)
{
  return bswap32(a3->sin6_port) >> 16;
}