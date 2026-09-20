// -[DLWProxyStream socks5AuthWithData:] @ 0x100193f98
void __cdecl -[DLWProxyStream socks5AuthWithData:](DLWProxyStream *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableData *v5; // x21
  NSMutableData *v6; // x21
  NSMutableData *v7; // x22
  _BYTE *v8; // x21
  NSMutableData *v9; // x22
  NSUInteger v10; // x23
  __int64 v11; // x24
  __int64 v12; // x25
  NSMutableData *v13; // x22
  NSUInteger v14; // x23
  unsigned __int64 v15; // x21
  NSMutableData *v16; // x22
  NSUInteger v17; // x23
  NSMutableData *v18; // x22
  NSUInteger v19; // x23
  NSMutableData *v20; // x22
  NSMutableData *v21; // x23
  NSData *v22; // x21
  __int16 *v23; // x2
  GCDAsyncSocket *v24; // x20
  void *v25; // x0
  NSMutableData *v26; // x22
  unsigned int v27; // w23
  NSData *v28; // x22
  GCDAsyncSocket *v29; // x0
  GCDAsyncSocket *v30; // x24
  __int64 v31; // x3
  _BYTE v32[2]; // [xsp+Ah] [xbp-46h] BYREF
  __int16 v33; // [xsp+Ch] [xbp-44h] BYREF
  __int16 v34; // [xsp+Eh] [xbp-42h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5AuthData](self, "socks5AuthData"));
  objc_release(v5);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5AuthData](self, "socks5AuthData"));
    -[NSMutableData appendData:](v6, "appendData:", v4);
  }
  else
  {
    v6 = (NSMutableData *)objc_msgSend(v4, "mutableCopy");
    -[DLWProxyStream setSocks5AuthData:](self, "setSocks5AuthData:", v6);
  }
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5AuthData](self, "socks5AuthData"));
  v8 = -[NSMutableData bytes](objc_retainAutorelease(v7), "bytes");
  objc_release(v7);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5AuthData](self, "socks5AuthData"));
  v10 = -[NSMutableData length](v9, "length");
  objc_release(v9);
  if ( v10 <= 1 )
    goto LABEL_5;
  if ( *v8 != 1 || (v11 = (unsigned __int8)v8[1], !v8[1]) )
  {
    -[DLWProxyStream setSocks5AuthData:](self, "setSocks5AuthData:", 0);
    v34 = 257;
    v23 = &v34;
LABEL_14:
    v22 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v23, 2));
    v24 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
    -[GCDAsyncSocket writeData:withTimeout:tag:](v24, "writeData:withTimeout:tag:", v22, -18, -1.0);
    v25 = v24;
LABEL_15:
    objc_release(v25);
    objc_release(v22);
    goto LABEL_16;
  }
  v12 = v11 + 2;
  v13 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5AuthData](self, "socks5AuthData"));
  v14 = -[NSMutableData length](v13, "length");
  objc_release(v13);
  if ( v14 <= v11 + 2 )
    goto LABEL_5;
  if ( !v8[v12] )
  {
    -[DLWProxyStream setSocks5AuthData:](self, "setSocks5AuthData:", 0);
    v33 = 257;
    v23 = &v33;
    goto LABEL_14;
  }
  v15 = v11 + (unsigned __int8)v8[v12] + 3;
  v16 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5AuthData](self, "socks5AuthData"));
  v17 = -[NSMutableData length](v16, "length");
  objc_release(v16);
  if ( v17 >= v15 )
  {
    v18 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5AuthData](self, "socks5AuthData"));
    v19 = -[NSMutableData length](v18, "length");
    objc_release(v18);
    if ( v19 <= v15 )
    {
      v22 = 0;
    }
    else
    {
      v20 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5AuthData](self, "socks5AuthData"));
      v21 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5AuthData](self, "socks5AuthData"));
      v22 = objc_retainAutoreleasedReturnValue(
              -[NSMutableData subdataWithRange:](
                v20,
                "subdataWithRange:",
                v15,
                (char *)-[NSMutableData length](v21, "length") - v15));
      objc_release(v21);
      objc_release(v20);
    }
    v26 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5AuthData](self, "socks5AuthData"));
    v27 = -[DLWProxyStream proxyShareSocks5AuthIsValid:](self, "proxyShareSocks5AuthIsValid:", v26);
    objc_release(v26);
    -[DLWProxyStream setSocks5AuthData:](self, "setSocks5AuthData:", 0);
    v32[0] = 1;
    v32[1] = v27 ^ 1;
    v28 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v32, 2));
    v29 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
    v30 = v29;
    if ( v27 )
      v31 = -2;
    else
      v31 = -18;
    -[GCDAsyncSocket writeData:withTimeout:tag:](v29, "writeData:withTimeout:tag:", v28, v31, -1.0);
    objc_release(v30);
    if ( (((unsigned __int8)v27 ^ 1) & 1) == 0 )
    {
      if ( -[NSData length](v22, "length") )
        -[DLWProxyStream parseSocks5ConnectData:](self, "parseSocks5ConnectData:", v22);
      else
        -[DLWProxyStream readLocalDataWithTag:maxLength:](self, "readLocalDataWithTag:maxLength:", -3, 0);
    }
    v25 = v28;
    goto LABEL_15;
  }
LABEL_5:
  -[DLWProxyStream readLocalDataWithTag:maxLength:](self, "readLocalDataWithTag:maxLength:", -19, 0);
LABEL_16:
  objc_release(v4);
}
