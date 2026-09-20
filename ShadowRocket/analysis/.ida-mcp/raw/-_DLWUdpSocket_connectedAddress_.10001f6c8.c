// -[DLWUdpSocket connectedAddress] @ 0x10001f6c8
id __cdecl -[DLWUdpSocket connectedAddress](DLWUdpSocket *self, SEL a2)
{
  __int64 v2; // x29
  __int64 v3; // x30
  int socketFD; // w0
  int v5; // w8
  NSData *v6; // x0
  socklen_t v8; // [xsp+Ch] [xbp-34h] BYREF
  sockaddr v9; // [xsp+10h] [xbp-30h] BYREF
  __int64 v10; // [xsp+20h] [xbp-20h]
  int v11; // [xsp+28h] [xbp-18h]
  __int64 v12; // [xsp+30h] [xbp-10h]
  __int64 v13; // [xsp+38h] [xbp-8h]

  socketFD = self->socketFD;
  if ( socketFD == -1 )
    return objc_autoreleaseReturnValue(0);
  v12 = v2;
  v13 = v3;
  *(_QWORD *)&v9.sa_len = 0;
  *(_QWORD *)&v9.sa_data[6] = 0;
  v11 = 0;
  v10 = 0;
  v8 = 28;
  v5 = getpeername(socketFD, &v9, &v8);
  v6 = 0;
  if ( !v5 )
    v6 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v9, v8));
  return objc_autoreleaseReturnValue(v6);
}
