// -[GCDAsyncUdpSocket indexOfInterfaceAddr4:] @ 0x1002254f8
unsigned int __cdecl -[GCDAsyncUdpSocket indexOfInterfaceAddr4:](GCDAsyncUdpSocket *self, SEL a2, id a3)
{
  id v3; // x0
  void *v4; // x19
  _DWORD *v5; // x20
  unsigned int v6; // w20
  ifaddrs *v8; // x0
  ifaddrs *v9; // x8
  sockaddr *ifa_addr; // x9
  ifaddrs *v11; // [xsp+8h] [xbp-18h] BYREF

  v3 = objc_retain(a3);
  v4 = v3;
  if ( v3
    && objc_msgSend(v3, "length") == (void *)16
    && (v5 = objc_msgSend(objc_retainAutorelease(v4), "bytes"), !getifaddrs(&v11)) )
  {
    v8 = v11;
    if ( v11 )
    {
      v9 = v11;
      while ( 1 )
      {
        ifa_addr = v9->ifa_addr;
        if ( ifa_addr->sa_family == 2 && *(_DWORD *)&ifa_addr->sa_data[2] == v5[1] )
          break;
        v9 = v9->ifa_next;
        if ( !v9 )
          goto LABEL_11;
      }
      v6 = if_nametoindex(v9->ifa_name);
      v8 = v11;
    }
    else
    {
LABEL_11:
      v6 = 0;
    }
    freeifaddrs(v8);
  }
  else
  {
    v6 = 0;
  }
  objc_release(v4);
  return v6;
}
