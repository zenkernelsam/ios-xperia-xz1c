// -[DLWTailscaleSocket localUDP6Port] @ 0x10012f058
unsigned __int16 __cdecl -[DLWTailscaleSocket localUDP6Port](DLWTailscaleSocket *self, SEL a2)
{
  int udp6Sock; // w0
  int v3; // w0
  bool v4; // zf
  unsigned int v5; // w8
  socklen_t v7; // [xsp+Ch] [xbp-24h] BYREF
  sockaddr v8; // [xsp+10h] [xbp-20h] BYREF
  __int64 v9; // [xsp+20h] [xbp-10h]
  int v10; // [xsp+28h] [xbp-8h]

  udp6Sock = self->_udp6Sock;
  if ( udp6Sock < 0 )
    return 0;
  v7 = 28;
  *(_QWORD *)&v8.sa_data[6] = 0;
  v9 = 0;
  *(_QWORD *)&v8.sa_len = 0;
  v10 = 0;
  v3 = getsockname(udp6Sock, &v8, &v7);
  v4 = v8.sa_family == 30 && v3 == 0;
  v5 = bswap32(*(unsigned __int16 *)v8.sa_data) >> 16;
  if ( v4 )
    return v5;
  else
    return 0;
}
