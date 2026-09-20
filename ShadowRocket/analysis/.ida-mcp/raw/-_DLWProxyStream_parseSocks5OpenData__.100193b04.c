// -[DLWProxyStream parseSocks5OpenData:] @ 0x100193b04
void __cdecl -[DLWProxyStream parseSocks5OpenData:](DLWProxyStream *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableData *v5; // x21
  NSMutableData *v6; // x21
  NSMutableData *v7; // x21
  NSUInteger v8; // x22
  NSMutableData *v9; // x21
  _BYTE *v10; // x22
  unsigned __int64 v11; // x21
  NSMutableData *v12; // x23
  NSUInteger v13; // x24
  NSMutableData *v14; // x23
  NSUInteger v15; // x24
  NSMutableData *v16; // x23
  NSMutableData *v17; // x24
  NSData *v18; // x21
  GCDAsyncSocket *v19; // x20
  void *v20; // x0
  unsigned int v21; // w0
  __int64 v22; // x8
  unsigned int v23; // w23
  unsigned __int8 *v24; // x9
  int v25; // w22
  int v26; // t1
  NSData *v27; // x22
  GCDAsyncSocket *v28; // x20
  GCDAsyncSocket *v29; // x24
  NSUInteger v30; // x0
  DLWProxyStream *v31; // x0
  __int64 v32; // x2
  _BYTE v33[2]; // [xsp+Eh] [xbp-32h] BYREF

  v4 = objc_retain(a3);
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x10000000);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5OpenData](self, "socks5OpenData"));
  objc_release(v5);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5OpenData](self, "socks5OpenData"));
    -[NSMutableData appendData:](v6, "appendData:", v4);
  }
  else
  {
    v6 = (NSMutableData *)objc_msgSend(v4, "mutableCopy");
    -[DLWProxyStream setSocks5OpenData:](self, "setSocks5OpenData:", v6);
  }
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5OpenData](self, "socks5OpenData"));
  v8 = -[NSMutableData length](v7, "length");
  objc_release(v7);
  if ( v8 <= 1 )
    goto LABEL_5;
  v9 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5OpenData](self, "socks5OpenData"));
  v10 = -[NSMutableData bytes](objc_retainAutorelease(v9), "bytes");
  objc_release(v9);
  if ( *v10 != 5 )
  {
    v18 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", "\x05\xFF", 2));
    -[DLWProxyStream setSocks5OpenData:](self, "setSocks5OpenData:", 0);
    v19 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
    -[GCDAsyncSocket writeData:withTimeout:tag:](v19, "writeData:withTimeout:tag:", v18, -18, -1.0);
    v20 = v19;
LABEL_20:
    objc_release(v20);
    objc_release(v18);
    goto LABEL_21;
  }
  v11 = (unsigned __int8)v10[1] + 2LL;
  v12 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5OpenData](self, "socks5OpenData"));
  v13 = -[NSMutableData length](v12, "length");
  objc_release(v12);
  if ( v13 >= v11 )
  {
    v14 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5OpenData](self, "socks5OpenData"));
    v15 = -[NSMutableData length](v14, "length");
    objc_release(v14);
    if ( v15 <= v11 )
    {
      v18 = 0;
    }
    else
    {
      v16 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5OpenData](self, "socks5OpenData"));
      v17 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5OpenData](self, "socks5OpenData"));
      v18 = objc_retainAutoreleasedReturnValue(
              -[NSMutableData subdataWithRange:](
                v16,
                "subdataWithRange:",
                v11,
                (char *)-[NSMutableData length](v17, "length") - v11));
      objc_release(v17);
      objc_release(v16);
    }
    v21 = -[DLWProxyStream requiresProxyShareAuthentication](self, "requiresProxyShareAuthentication");
    v22 = (unsigned __int8)v10[1];
    if ( v10[1] )
    {
      v23 = v21;
      v24 = v10 + 2;
      if ( v21 )
        v25 = 2;
      else
        v25 = 0;
      while ( 1 )
      {
        v26 = *v24++;
        if ( v26 == v25 )
          break;
        if ( !--v22 )
          goto LABEL_18;
      }
      -[DLWProxyStream setSocks5OpenData:](self, "setSocks5OpenData:", 0);
      v33[0] = 5;
      v33[1] = v25;
      v27 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v33, 2));
      v29 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
      -[GCDAsyncSocket writeData:withTimeout:tag:](v29, "writeData:withTimeout:tag:", v27, -2, -1.0);
      objc_release(v29);
      v30 = -[NSData length](v18, "length");
      if ( v23 )
      {
        if ( v30 )
        {
          -[DLWProxyStream socks5AuthWithData:](self, "socks5AuthWithData:", v18);
          goto LABEL_19;
        }
        v31 = self;
        v32 = -19;
      }
      else
      {
        if ( v30 )
        {
          -[DLWProxyStream parseSocks5ConnectData:](self, "parseSocks5ConnectData:", v18);
          goto LABEL_19;
        }
        v31 = self;
        v32 = -3;
      }
      -[DLWProxyStream readLocalDataWithTag:maxLength:](v31, "readLocalDataWithTag:maxLength:", v32, 0);
      goto LABEL_19;
    }
LABEL_18:
    v27 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", "\x05\xFF", 2));
    -[DLWProxyStream setSocks5OpenData:](self, "setSocks5OpenData:", 0);
    v28 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
    -[GCDAsyncSocket writeData:withTimeout:tag:](v28, "writeData:withTimeout:tag:", v27, -18, -1.0);
    objc_release(v28);
LABEL_19:
    v20 = v27;
    goto LABEL_20;
  }
LABEL_5:
  -[DLWProxyStream readLocalDataWithTag:maxLength:](self, "readLocalDataWithTag:maxLength:", -1, 0);
LABEL_21:
  objc_release(v4);
}
