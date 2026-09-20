// +[GCDAsyncUdpSocket portFromSockaddr6:] @ 0x10022cc7c size=0x10
unsigned __int16 __cdecl +[GCDAsyncUdpSocket portFromSockaddr6:](id a1, SEL a2, const sockaddr_in6 *a3)
{
  return bswap32(a3->sin6_port) >> 16;
}