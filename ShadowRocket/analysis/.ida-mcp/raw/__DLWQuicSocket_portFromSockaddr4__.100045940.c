// +[DLWQuicSocket portFromSockaddr4:] @ 0x100045940 size=0x10
unsigned __int16 __cdecl +[DLWQuicSocket portFromSockaddr4:](id a1, SEL a2, const sockaddr_in *a3)
{
  return bswap32(a3->sin_port) >> 16;
}