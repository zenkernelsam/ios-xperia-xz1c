// -[DLWTailscaleSocket sendUdp6ToIp:port:scopeId:data:len:] @ 0x10013a06c
// local variable allocation has failed, the output may be wrong!
int __cdecl -[DLWTailscaleSocket sendUdp6ToIp:port:scopeId:data:len:](
        DLWTailscaleSocket *self,
        SEL a2,
        const char *a3,
        unsigned __int16 a4,
        unsigned int a5,
        const char *a6,
        unsigned __int64 a7)
{
  int result; // w0
  __int64 v12; // x19
  int udp6Sock; // w0
  ssize_t v15; // x0
  ssize_t v16; // x21
  int v17; // w20
  DLWLogger *v18; // x21
  DLWLogger *v19; // x22
  _BYTE v20[24]; // [xsp+24h] [xbp-9Ch] BYREF
  unsigned int v21; // [xsp+3Ch] [xbp-84h]
  char v22[16]; // [xsp+40h] [xbp-80h] BYREF
  _WORD v23[15]; // [xsp+50h] [xbp-70h] BYREF

  result = -1;
  if ( a3 && a6 && a7 )
  {
    v12 = a4;
    *(_OWORD *)v22 = 0u;
    memset(v23, 0, sizeof(v23));
    inet_ntop(30, a3, v22, 0x2Eu);
    udp6Sock = self->_udp6Sock;
    if ( udp6Sock < 0 )
    {
      if ( !-[DLWTailscaleSocket setupUDP6Socket](self, "setupUDP6Socket") )
        return -1;
      udp6Sock = self->_udp6Sock;
    }
    *(_DWORD *)&v20[4] = 0;
    *(_WORD *)v20 = 7708;
    *(_WORD *)&v20[2] = __rev16(v12);
    v21 = a5;
    *(_OWORD *)&v20[8] = *(_OWORD *)a3;
    v15 = sendto(udp6Sock, a6, a7, 0, (const sockaddr *)v20, 0x1Cu);
    if ( v15 < 0 )
    {
      v17 = *__error();
      if ( byte_100804E10 == 1 )
      {
        v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](
          v18,
          "log:format:",
          1,
          CFSTR("tailscale: UDP6 sendto [%s]:%u failed: %s"),
          v22,
          v12,
          strerror(v17));
        objc_release(v18);
      }
      if ( (unsigned int)(v17 - 49) <= 0x10 && ((1 << (v17 - 49)) & 0x18007) != 0 )
        return -8;
    }
    else
    {
      v16 = v15;
      if ( v15 == a7 )
        return 0;
      if ( byte_100804E10 == 1 )
      {
        v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](
          v19,
          "log:format:",
          1,
          CFSTR("tailscale: UDP6 sendto [%s]:%u partial write %zd/%zu"),
          v22,
          v12,
          v16,
          a7);
        objc_release(v19);
      }
    }
    return -1;
  }
  return result;
}
