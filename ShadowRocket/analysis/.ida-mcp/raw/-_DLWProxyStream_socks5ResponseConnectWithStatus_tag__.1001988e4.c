// -[DLWProxyStream socks5ResponseConnectWithStatus:tag:] @ 0x1001988e4
void __cdecl -[DLWProxyStream socks5ResponseConnectWithStatus:tag:](
        DLWProxyStream *self,
        SEL a2,
        unsigned __int8 a3,
        signed __int64 a4)
{
  GCDAsyncSocket *v7; // x23
  NSData *v8; // x19
  void *v9; // x0
  size_t v10; // x23
  char v11; // w26
  __int64 v12; // x27
  size_t v13; // x24
  __int64 v14; // x28
  _BYTE *v15; // x25
  _WORD *v16; // x22
  NSData *v17; // x22
  GCDAsyncSocket *v18; // x21

  -[DLWProxyStream setSocks5Request:](self, "setSocks5Request:", 0);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
  v8 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket localAddress](v7, "localAddress"));
  objc_release(v7);
  if ( v8 )
  {
    v9 = -[NSData length](v8, "length");
    if ( v9 == (void *)16 )
      v10 = 10;
    else
      v10 = 22;
    if ( v9 == (void *)16 )
      v11 = 1;
    else
      v11 = 4;
    if ( v9 == (void *)16 )
      v12 = 2;
    else
      v12 = 4;
    if ( v9 == (void *)16 )
      v13 = 4;
    else
      v13 = 16;
    if ( v9 == (void *)16 )
      v14 = 8;
    else
      v14 = 16;
    v15 = malloc(v10);
    *v15 = 5;
    v15[1] = a3;
    v15[2] = 0;
    v15[3] = v11;
    v16 = -[NSData bytes](objc_retainAutorelease(v8), "bytes");
    memcpy(v15 + 4, &v16[v12], v13);
    *(_WORD *)&v15[v14] = v16[1];
    v17 = objc_retainAutoreleasedReturnValue(
            +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
              &OBJC_CLASS___NSData,
              "dataWithBytesNoCopy:length:freeWhenDone:",
              v15,
              v10,
              1));
    v18 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
    -[GCDAsyncSocket writeData:withTimeout:tag:](v18, "writeData:withTimeout:tag:", v17, a4, -1.0);
    objc_release(v18);
    objc_release(v17);
  }
  else if ( a4 == -18 )
  {
    -[DLWProxyStream close](self, "close");
  }
  objc_release(v8);
}
