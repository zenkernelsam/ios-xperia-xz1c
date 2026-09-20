// -[DLWUdpSocket getLocalHost:port:] @ 0x10001f5a0
bool __cdecl -[DLWUdpSocket getLocalHost:port:](DLWUdpSocket *self, SEL a2, id *a3, unsigned __int16 *a4)
{
  int socketFD; // w0
  bool v7; // w21
  NSData *v8; // x22
  socklen_t v10; // [xsp+Ch] [xbp-44h] BYREF
  sockaddr v11; // [xsp+10h] [xbp-40h] BYREF
  __int64 v12; // [xsp+20h] [xbp-30h]
  int v13; // [xsp+28h] [xbp-28h]

  socketFD = self->socketFD;
  if ( socketFD == -1 )
    return 0;
  *(_QWORD *)&v11.sa_len = 0;
  *(_QWORD *)&v11.sa_data[6] = 0;
  v13 = 0;
  v12 = 0;
  v10 = 28;
  v7 = 0;
  if ( !getsockname(socketFD, &v11, &v10) )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v11, v10));
    v7 = +[GCDAsyncSocket getHost:port:fromAddress:](
           &OBJC_CLASS___GCDAsyncSocket,
           "getHost:port:fromAddress:",
           a3,
           a4,
           v8);
    objc_release(v8);
  }
  return v7;
}
