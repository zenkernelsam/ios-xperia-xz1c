// -[DLWOpenConnectSocket sendCSTPFrameWithType:payload:] @ 0x100120c8c
void __cdecl -[DLWOpenConnectSocket sendCSTPFrameWithType:payload:](
        DLWOpenConnectSocket *self,
        SEL a2,
        unsigned __int8 a3,
        id a4)
{
  NSData *v6; // x20
  DLWChainSocket *v7; // x21
  size_t v8; // x21
  char *v9; // x23
  NSData *v10; // x22
  DLWChainSocket *v11; // x19
  DLWNetworkUsage *v12; // x19

  v6 = (NSData *)objc_retain(a4);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket socket](self, "socket"));
  objc_release(v7);
  if ( v7 )
  {
    if ( v6 )
    {
      v8 = -[NSData length](v6, "length");
      if ( v8 >> 16 )
        goto LABEL_9;
    }
    else
    {
      v8 = 0;
    }
    v9 = (char *)malloc(v8 + 8);
    *(_DWORD *)v9 = 21386323;
    v9[4] = BYTE1(v8);
    v9[5] = v8;
    v9[6] = a3;
    v9[7] = 0;
    if ( v8 )
      memcpy(v9 + 8, -[NSData bytes](objc_retainAutorelease(v6), "bytes"), v8);
    v10 = objc_retainAutoreleasedReturnValue(
            +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
              &OBJC_CLASS___NSData,
              "dataWithBytesNoCopy:length:freeWhenDone:",
              v9,
              v8 + 8,
              1));
    objc_release(v6);
    v11 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket socket](self, "socket"));
    -[DLWChainSocket writeData:withTimeout:tag:](v11, "writeData:withTimeout:tag:", v10, 0, -1.0);
    objc_release(v11);
    v12 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage proxyOutBytes:](v12, "proxyOutBytes:", v8 + 8);
    objc_release(v12);
    v6 = v10;
  }
LABEL_9:
  objc_release(v6);
}
