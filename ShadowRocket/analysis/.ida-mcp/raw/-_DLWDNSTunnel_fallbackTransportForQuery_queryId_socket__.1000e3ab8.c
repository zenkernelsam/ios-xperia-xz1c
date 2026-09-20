// -[DLWDNSTunnel fallbackTransportForQuery:queryId:socket:] @ 0x1000e3ab8 size=0xd0
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWDNSTunnel fallbackTransportForQuery:queryId:socket:](
        DLWDNSTunnel *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        id a5)
{
  __int64 v6; // x21
  id v7; // x19
  id v8; // x20
  void *v9; // x22
  unsigned __int8 v10; // w21
  unsigned __int16 v12; // [xsp+Eh] [xbp-22h] BYREF

  v6 = a4;
  v7 = objc_retain(a3);
  v8 = objc_retain(a5);
  if ( v7
    && (unsigned int)objc_msgSend(v7, "isActive")
    && (unsigned int)objc_msgSend(v8, "canFallbackTransportForQueryId:", v6) )
  {
    v12 = 255;
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "dataForQueryId:type:", v6, &v12));
    if ( v9 )
      v10 = (unsigned __int8)objc_msgSend(v8, "writeFallbackDNSData:type:", v9, v12);
    else
      v10 = 0;
    objc_release(v9);
  }
  else
  {
    v10 = 0;
  }
  objc_release(v8);
  objc_release(v7);
  return v10;
}