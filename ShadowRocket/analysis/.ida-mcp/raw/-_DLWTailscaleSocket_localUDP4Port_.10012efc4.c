// -[DLWTailscaleSocket localUDP4Port] @ 0x10012efc4
unsigned __int16 __cdecl -[DLWTailscaleSocket localUDP4Port](DLWTailscaleSocket *self, SEL a2)
{
  int udp4Sock; // w0
  int v3; // w0
  bool v4; // zf
  unsigned int v5; // w8
  socklen_t v7; // [xsp+4h] [xbp-1Ch] BYREF
  sockaddr v8; // [xsp+8h] [xbp-18h] BYREF

  udp4Sock = self->_udp4Sock;
  if ( udp4Sock < 0 )
    return 0;
  v7 = 16;
  *(_QWORD *)&v8.sa_len = 0;
  *(_QWORD *)&v8.sa_data[6] = 0;
  v3 = getsockname(udp4Sock, &v8, &v7);
  v4 = v8.sa_family == 2 && v3 == 0;
  v5 = bswap32(*(unsigned __int16 *)v8.sa_data) >> 16;
  if ( v4 )
    return v5;
  else
    return 0;
}
