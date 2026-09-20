// -[GCDAsyncUdpSocket indexOfInterfaceAddr6:] @ 0x1002255b8
unsigned int __cdecl -[GCDAsyncUdpSocket indexOfInterfaceAddr6:](GCDAsyncUdpSocket *self, SEL a2, id a3)
{
  id v3; // x0
  void *v4; // x19
  _QWORD *v5; // x20
  unsigned int v6; // w20
  ifaddrs *v8; // x0
  ifaddrs *v9; // x8
  sockaddr *ifa_addr; // x9
  __int64 v11; // x9
  __int64 v12; // x10
  ifaddrs *v14; // [xsp+8h] [xbp-18h] BYREF

  v3 = objc_retain(a3);
  v4 = v3;
  if ( v3
    && objc_msgSend(v3, "length") == (void *)28
    && (v5 = objc_msgSend(objc_retainAutorelease(v4), "bytes"), !getifaddrs(&v14)) )
  {
    v8 = v14;
    if ( v14 )
    {
      v9 = v14;
      while ( 1 )
      {
        ifa_addr = v9->ifa_addr;
        if ( ifa_addr->sa_family == 30 )
        {
          v12 = *(_QWORD *)&ifa_addr->sa_data[6];
          v11 = *(_QWORD *)&ifa_addr[1].sa_len;
          if ( v12 == v5[1] && v11 == v5[2] )
            break;
        }
        v9 = v9->ifa_next;
        if ( !v9 )
          goto LABEL_14;
      }
      v6 = if_nametoindex(v9->ifa_name);
      v8 = v14;
    }
    else
    {
LABEL_14:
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
