// -[DLWDNSQuery initWithDelegate:host:packet:payload:] @ 0x1000a3584
DLWDNSQuery *__cdecl -[DLWDNSQuery initWithDelegate:host:packet:payload:](
        DLWDNSQuery *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6)
{
  id v10; // x19
  id v11; // x20
  id v12; // x21
  id v13; // x23
  DLWDNSQuery *v14; // x0
  DLWDNSQuery *v15; // x22
  int v16; // w9
  unsigned __int16 v17; // w24
  unsigned int v18; // w11
  void *v19; // x24
  void *v20; // x25
  __int16 v22; // [xsp+Ch] [xbp-54h] BYREF
  unsigned __int16 v23; // [xsp+Eh] [xbp-52h] BYREF
  objc_super v24; // [xsp+10h] [xbp-50h] BYREF

  v10 = objc_retain(a3);
  v11 = objc_retain(a4);
  v12 = objc_retain(a5);
  v13 = objc_retain(a6);
  v24.receiver = self;
  v24.super_class = (Class)&OBJC_CLASS___DLWDNSQuery;
  v14 = -[DLWDNSQuery init](&v24, "init");
  v15 = v14;
  if ( v14 )
  {
    -[DLWDNSQuery setCount:](v14, "setCount:", 0);
    if ( !v13 )
      v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "udpPayload"));
    do
    {
      v16 = __ldxr((unsigned int *)&dword_100801528);
      v17 = v16 + 2;
    }
    while ( __stxr(v16 + 2, (unsigned int *)&dword_100801528) );
    if ( v16 >= 65534 )
    {
      do
        v18 = __ldxr((unsigned int *)&dword_100801528);
      while ( __stxr(v18 - v16, (unsigned int *)&dword_100801528) );
      v17 = v18 - v16;
    }
    v23 = 0;
    objc_msgSend(v13, "getBytes:range:", &v23, 0, 2);
    -[DLWDNSQuery setOtherId:](v15, "setOtherId:", bswap32(v23) >> 16);
    -[DLWDNSQuery setQueryId:](v15, "setQueryId:", v17);
    v22 = __rev16(-[DLWDNSQuery queryId](v15, "queryId"));
    v19 = objc_msgSend(v13, "mutableCopy");
    objc_msgSend(v19, "replaceBytesInRange:withBytes:length:", 0, 2, &v22, 2);
    -[DLWDNSQuery setPayload:](v15, "setPayload:", v19);
    v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "udpHeader"));
    -[DLWDNSQuery setHeader:](v15, "setHeader:", v20);
    objc_release(v20);
    -[DLWDNSQuery setDelegate:](v15, "setDelegate:", v10);
    -[DLWDNSQuery setHost:](v15, "setHost:", v11);
    -[DLWDNSQuery setSince:](v15, "setSince:", CFAbsoluteTimeGetCurrent());
    -[DLWDNSQuery setSupportsIPv4:](v15, "setSupportsIPv4:", objc_msgSend(v10, "supportsIPv4"));
    -[DLWDNSQuery setSupportsIPv6:](v15, "setSupportsIPv6:", objc_msgSend(v10, "supportsIPv6"));
    -[DLWDNSQuery setPreferIPv6:](v15, "setPreferIPv6:", objc_msgSend(v10, "preferIPv6"));
    objc_release(v19);
  }
  objc_release(v13);
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
  return v15;
}
