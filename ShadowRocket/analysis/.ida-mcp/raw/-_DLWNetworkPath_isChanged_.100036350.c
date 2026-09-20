// -[DLWNetworkPath isChanged] @ 0x100036350
bool __cdecl -[DLWNetworkPath isChanged](DLWNetworkPath *self, SEL a2)
{
  _BOOL4 v3; // w0
  unsigned __int64 v4; // x20
  ifaddrs *v5; // x23
  NSString *v6; // x22
  ifaddrs *v7; // x0
  ifaddrs *v9; // [xsp+8h] [xbp-48h] BYREF

  v3 = -[DLWNetworkPath isSatisfied](self, "isSatisfied");
  if ( v3 )
  {
    v3 = -[DLWNetworkPath isCellular](self, "isCellular");
    if ( v3 )
    {
      v3 = -[DLWNetworkPath supportsIPv4](self, "supportsIPv4");
      if ( v3 )
      {
        if ( getifaddrs(&v9) )
        {
          LOBYTE(v3) = 0;
        }
        else
        {
          v4 = -[DLWNetworkPath bridge](self, "bridge");
          -[DLWNetworkPath setBridge:](self, "setBridge:", 0);
          v5 = v9;
          if ( v9 )
          {
            do
            {
              if ( (v5->ifa_flags & 9) == 1 && v5->ifa_addr->sa_family == 2 )
              {
                v6 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v5->ifa_name));
                if ( -[NSString hasPrefix:](v6, "hasPrefix:", CFSTR("bridge")) )
                  -[DLWNetworkPath setBridge:](
                    self,
                    "setBridge:",
                    -[DLWNetworkPath bridge](self, "bridge") ^ *(unsigned int *)&v5->ifa_addr->sa_data[2]);
                objc_release(v6);
              }
              v5 = v5->ifa_next;
            }
            while ( v5 );
            v7 = v9;
          }
          else
          {
            v7 = 0;
          }
          freeifaddrs(v7);
          LOBYTE(v3) = v4 != -[DLWNetworkPath bridge](self, "bridge");
        }
      }
    }
  }
  return v3;
}
