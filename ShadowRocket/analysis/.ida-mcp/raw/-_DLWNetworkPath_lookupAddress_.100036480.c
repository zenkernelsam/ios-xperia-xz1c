// -[DLWNetworkPath lookupAddress] @ 0x100036480
bool __cdecl -[DLWNetworkPath lookupAddress](DLWNetworkPath *self, SEL a2)
{
  bool v3; // w19
  ifaddrs *v4; // x27
  NSString *v5; // x21
  NSString *v6; // x22
  NSString *v7; // x25
  unsigned __int8 *p_sa_len; // x20
  int v9; // w8
  NSString *v10; // x21
  unsigned int v11; // w26
  NSString *v12; // x22
  unsigned int v13; // w26
  ifaddrs *v14; // x0
  const __CFString *v15; // x8
  const __CFString *v16; // x2
  NSString *v17; // x20
  ifaddrs *v19; // [xsp+0h] [xbp-90h] BYREF
  char v20[46]; // [xsp+Ah] [xbp-86h] BYREF

  -[DLWNetworkPath setAddress:](self, "setAddress:", &stru_100735290);
  -[DLWNetworkPath setBridge:](self, "setBridge:", 0);
  if ( !-[DLWNetworkPath supportsIPv4](self, "supportsIPv4") && !-[DLWNetworkPath supportsIPv6](self, "supportsIPv6")
    || getifaddrs(&v19) )
  {
    return 0;
  }
  v4 = v19;
  if ( v19 )
  {
    v5 = 0;
    v6 = 0;
    do
    {
      if ( (v4->ifa_flags & 9) == 1 )
      {
        v7 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v4->ifa_name));
        if ( !-[NSString hasPrefix:](v7, "hasPrefix:", CFSTR("utun")) )
        {
          p_sa_len = &v4->ifa_addr->sa_len;
          v9 = p_sa_len[1];
          if ( v9 == 30 )
          {
            if ( !v6 )
            {
              if ( -[DLWNetworkPath supportsIPv6](self, "supportsIPv6") )
              {
                v12 = objc_retainAutoreleasedReturnValue(-[DLWNetworkPath interfaceName](self, "interfaceName"));
                v13 = -[NSString isEqualToString:](v7, "isEqualToString:", v12);
                objc_release(v12);
                if ( v13 )
                {
                  inet_ntop(30, p_sa_len + 8, v20, 0x2Eu);
                  v6 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v20));
                }
                else
                {
                  v6 = 0;
                }
              }
              else
              {
                v6 = 0;
              }
            }
          }
          else if ( v9 == 2 )
          {
            if ( !v5 )
            {
              if ( -[DLWNetworkPath supportsIPv4](self, "supportsIPv4") )
              {
                v10 = objc_retainAutoreleasedReturnValue(-[DLWNetworkPath interfaceName](self, "interfaceName"));
                v11 = -[NSString isEqualToString:](v7, "isEqualToString:", v10);
                objc_release(v10);
                if ( v11 )
                {
                  inet_ntop(2, p_sa_len + 4, v20, 0x10u);
                  v5 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v20));
                }
                else
                {
                  v5 = 0;
                }
              }
              else
              {
                v5 = 0;
              }
            }
            if ( -[DLWNetworkPath supportsIPv4](self, "supportsIPv4")
              && -[NSString hasPrefix:](v7, "hasPrefix:", CFSTR("bridge")) )
            {
              -[DLWNetworkPath setBridge:](
                self,
                "setBridge:",
                -[DLWNetworkPath bridge](self, "bridge") ^ *((unsigned int *)p_sa_len + 1));
            }
          }
        }
        objc_release(v7);
      }
      v4 = v4->ifa_next;
    }
    while ( v4 );
    v14 = v19;
  }
  else
  {
    v14 = 0;
    v6 = 0;
    v5 = 0;
  }
  freeifaddrs(v14);
  if ( v6 )
    v15 = (const __CFString *)v6;
  else
    v15 = &stru_100735290;
  if ( v5 )
    v16 = (const __CFString *)v5;
  else
    v16 = v15;
  -[DLWNetworkPath setAddress:](self, "setAddress:", v16);
  v17 = objc_retainAutoreleasedReturnValue(-[DLWNetworkPath address](self, "address"));
  v3 = -[NSString length](v17, "length") != 0;
  objc_release(v17);
  objc_release(v6);
  objc_release(v5);
  return v3;
}
