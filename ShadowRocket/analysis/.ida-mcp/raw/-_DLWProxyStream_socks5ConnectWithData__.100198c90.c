// -[DLWProxyStream socks5ConnectWithData:] @ 0x100198c90
void __cdecl -[DLWProxyStream socks5ConnectWithData:](DLWProxyStream *self, SEL a2, id a3)
{
  id v4; // x19
  _BYTE *v5; // x0
  int v6; // w23
  unsigned __int64 v7; // x22
  id v8; // x21
  __int64 v9; // x1
  void *v10; // x22
  id v11; // [xsp+0h] [xbp-40h] BYREF
  unsigned __int8 v12; // [xsp+Dh] [xbp-33h] BYREF
  unsigned __int16 v13; // [xsp+Eh] [xbp-32h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_msgSend(objc_retainAutorelease(v4), "bytes");
  if ( *v5 == 5 && (v6 = (unsigned __int8)v5[1], (v6 & 0xFFFFFFFD) == 1) )
  {
    v12 = 0;
    v11 = 0;
    v7 = -[DLWProxyStream socks5ParseAddress:host:port:type:](
           self,
           "socks5ParseAddress:host:port:type:",
           v4,
           &v11,
           &v13,
           &v12);
    v8 = objc_retain(v11);
    if ( v7 && v13 )
    {
      -[DLWScriptStream setHost:](self, "setHost:", v8);
      -[DLWScriptStream setPort:](self, "setPort:", v13);
      -[DLWScriptStream setUserAgent:](self, "setUserAgent:", CFSTR("SOCKS5"));
      if ( v6 == 1 )
      {
        -[DLWProxyStream socks5ConnectWithType:](self, "socks5ConnectWithType:", v12);
      }
      else
      {
        v10 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v9);
        -[DLWProxyStream setRelaySockets:](self, "setRelaySockets:", v10);
        objc_release(v10);
        -[DLWProxyStream socks5RelayWithRequest:](self, "socks5RelayWithRequest:", v4);
      }
    }
    else
    {
      -[DLWProxyStream socks5ResponseConnectWithStatus:tag:](self, "socks5ResponseConnectWithStatus:tag:", 8, -18);
    }
    objc_release(v8);
  }
  else
  {
    -[DLWProxyStream socks5ResponseConnectWithStatus:tag:](self, "socks5ResponseConnectWithStatus:tag:", 7, -18);
  }
  objc_release(v4);
}
