// -[DLWProxyStream parseSocks5ConnectData:] @ 0x100198a4c
void __cdecl -[DLWProxyStream parseSocks5ConnectData:](DLWProxyStream *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableData *v5; // x21
  NSMutableData *v6; // x21
  NSMutableData *v7; // x21
  NSUInteger v8; // x22
  NSMutableData *v9; // x22
  _BYTE *v10; // x21
  NSMutableData *v11; // x22
  NSUInteger v12; // x23
  int v13; // w8
  unsigned __int64 v14; // x23
  DLWProxyStream *v15; // x0
  __int64 v16; // x2
  NSMutableData *v17; // x22
  NSUInteger v18; // x23
  NSMutableData *v19; // x21
  NSUInteger v20; // x22
  NSMutableData *v21; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5ConnectData](self, "socks5ConnectData"));
  objc_release(v5);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5ConnectData](self, "socks5ConnectData"));
    -[NSMutableData appendData:](v6, "appendData:", v4);
  }
  else
  {
    v6 = (NSMutableData *)objc_msgSend(v4, "mutableCopy");
    -[DLWProxyStream setSocks5ConnectData:](self, "setSocks5ConnectData:", v6);
  }
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5ConnectData](self, "socks5ConnectData"));
  v8 = -[NSMutableData length](v7, "length");
  objc_release(v7);
  if ( v8 <= 1 )
    goto LABEL_5;
  v9 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5ConnectData](self, "socks5ConnectData"));
  v10 = -[NSMutableData bytes](objc_retainAutorelease(v9), "bytes");
  objc_release(v9);
  if ( *v10 != 5 || (v10[1] & 0xFD) != 1 )
  {
    -[DLWProxyStream setSocks5ConnectData:](self, "setSocks5ConnectData:", 0);
    v15 = self;
    v16 = 7;
LABEL_14:
    -[DLWProxyStream socks5ResponseConnectWithStatus:tag:](v15, "socks5ResponseConnectWithStatus:tag:", v16, -18);
    goto LABEL_15;
  }
  v11 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5ConnectData](self, "socks5ConnectData"));
  v12 = -[NSMutableData length](v11, "length");
  objc_release(v11);
  if ( v12 > 3 )
  {
    v13 = (unsigned __int8)v10[3];
    if ( v13 == 1 )
    {
      v14 = 10;
      goto LABEL_21;
    }
    if ( v13 != 3 )
    {
      if ( v13 == 4 )
      {
        v14 = 22;
        goto LABEL_21;
      }
      goto LABEL_19;
    }
    v17 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5ConnectData](self, "socks5ConnectData"));
    v18 = -[NSMutableData length](v17, "length");
    objc_release(v17);
    if ( v18 > 4 )
    {
      if ( !v10[4] )
      {
LABEL_19:
        -[DLWProxyStream setSocks5ConnectData:](self, "setSocks5ConnectData:", 0);
        v15 = self;
        v16 = 8;
        goto LABEL_14;
      }
      v14 = (unsigned __int8)v10[4] + 7LL;
LABEL_21:
      v19 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5ConnectData](self, "socks5ConnectData"));
      v20 = -[NSMutableData length](v19, "length");
      objc_release(v19);
      if ( v20 >= v14 )
      {
        v21 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5ConnectData](self, "socks5ConnectData"));
        -[DLWProxyStream setSocks5ConnectData:](self, "setSocks5ConnectData:", 0);
        -[DLWProxyStream socks5ConnectWithData:](self, "socks5ConnectWithData:", v21);
        objc_release(v21);
        goto LABEL_15;
      }
    }
  }
LABEL_5:
  -[DLWProxyStream readLocalDataWithTag:maxLength:](self, "readLocalDataWithTag:maxLength:", -3, 0);
LABEL_15:
  objc_release(v4);
}
