// +[GCDAsyncUdpSocket portFromSockaddr4:] @ 0x10022cc6c size=0x10
unsigned __int16 __cdecl +[GCDAsyncUdpSocket portFromSockaddr4:](id a1, SEL a2, const sockaddr_in *a3)
{
  return bswap32(a3->sin_port) >> 16;
}