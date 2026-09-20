// -[DLWTailscaleSocket sendUdp4ToIp:port:data:len:] @ 0x100139e84
// local variable allocation has failed, the output may be wrong!
int __cdecl -[DLWTailscaleSocket sendUdp4ToIp:port:data:len:](
        DLWTailscaleSocket *self,
        SEL a2,
        const char *a3,
        unsigned __int16 a4,
        const char *a5,
        unsigned __int64 a6)
{
  int result; // w0
  __int64 v10; // x19
  int udp4Sock; // w0
  ssize_t v13; // x0
  ssize_t v14; // x21
  int v15; // w20
  DLWLogger *v16; // x21
  DLWLogger *v17; // x22
  sockaddr v18; // [xsp+28h] [xbp-58h] BYREF
  char v19[8]; // [xsp+38h] [xbp-48h] BYREF
  __int64 v20; // [xsp+40h] [xbp-40h]

  result = -1;
  if ( a3 && a5 && a6 )
  {
    v10 = a4;
    *(_QWORD *)v19 = 0;
    v20 = 0;
    inet_ntop(2, a3, v19, 0x10u);
    udp4Sock = self->_udp4Sock;
    if ( udp4Sock < 0 )
    {
      if ( !-[DLWTailscaleSocket setupUDPSocket](self, "setupUDPSocket") )
        return -1;
      udp4Sock = self->_udp4Sock;
    }
    *(_QWORD *)&v18.sa_data[6] = 0;
    *(_WORD *)&v18.sa_len = 528;
    *(_WORD *)v18.sa_data = __rev16(v10);
    *(_DWORD *)&v18.sa_data[2] = *(_DWORD *)a3;
    v13 = sendto(udp4Sock, a5, a6, 0, &v18, 0x10u);
    if ( v13 < 0 )
    {
      v15 = *__error();
      if ( byte_100804E10 == 1 )
      {
        v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](
          v16,
          "log:format:",
          1,
          CFSTR("tailscale: UDP sendto %s:%u failed: %s"),
          v19,
          v10,
          strerror(v15));
        objc_release(v16);
      }
      if ( (unsigned int)(v15 - 49) <= 0x10 && ((1 << (v15 - 49)) & 0x18007) != 0 )
        return -8;
    }
    else
    {
      v14 = v13;
      if ( v13 == a6 )
        return 0;
      if ( byte_100804E10 == 1 )
      {
        v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](
          v17,
          "log:format:",
          1,
          CFSTR("tailscale: UDP sendto %s:%u partial write %zd/%zu"),
          v19,
          v10,
          v14,
          a6);
        objc_release(v17);
      }
    }
    return -1;
  }
  return result;
}
