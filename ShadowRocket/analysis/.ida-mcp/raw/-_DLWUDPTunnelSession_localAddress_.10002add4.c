// -[DLWUDPTunnelSession localAddress] @ 0x10002add4 size=0x124
id __cdecl -[DLWUDPTunnelSession localAddress](DLWUDPTunnelSession *self, SEL a2)
{
  NSData *v3; // x21
  unsigned __int8 *v4; // x19
  int v5; // w8
  __int64 v6; // x3
  __int64 *v7; // x2
  __int64 v9; // [xsp+8h] [xbp-48h] BYREF
  __int64 v10; // [xsp+10h] [xbp-40h]
  __int64 v11; // [xsp+18h] [xbp-38h]
  int v12; // [xsp+20h] [xbp-30h]

  v3 = objc_retainAutoreleasedReturnValue(-[DLWUDPTunnelSession address](self, "address"));
  v4 = -[NSData bytes](objc_retainAutorelease(v3), "bytes");
  objc_release(v3);
  v5 = v4[1];
  if ( v5 == 30 )
  {
    v9 = 0;
    v10 = 0;
    v12 = 0;
    v11 = 0;
    __memcpy_chk(&v9, v4, *v4, 28);
    WORD1(v9) = __rev16(-[DLWUDPTunnelSession localPort](self, "localPort"));
    v10 = 0;
    v11 = 0;
  }
  else
  {
    if ( v5 != 2 )
    {
      v7 = 0;
      v6 = 0;
      return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v7, v6)));
    }
    v9 = 0;
    v10 = 0;
    __memcpy_chk(&v9, v4, *v4, 16);
    WORD1(v9) = __rev16(-[DLWUDPTunnelSession localPort](self, "localPort"));
    HIDWORD(v9) = 0;
  }
  v6 = *v4;
  v7 = &v9;
  return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v7, v6)));
}