// -[DLWInterfaceManager lookupUtunIndex] @ 0x100037580
void __cdecl -[DLWInterfaceManager lookupUtunIndex](DLWInterfaceManager *self, SEL a2)
{
  int v3; // w20
  DLWLogger *v4; // x21
  ifaddrs *v5; // x21
  sockaddr *ifa_addr; // x10
  DLWLogger *v7; // x19
  DLWLogger *v8; // x20
  DLWLogger *v9; // x20
  ifaddrs *v10; // [xsp+8h] [xbp-38h] BYREF

  v3 = getifaddrs(&v10);
  if ( byte_100804E10 == 1 )
  {
    v4 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v4, "log:format:", 3, CFSTR("network manager lookup utun interface index"));
    objc_release(v4);
  }
  if ( !v3 )
  {
    v5 = v10;
    if ( v10 )
    {
      while ( 1 )
      {
        if ( (v5->ifa_flags & 9) == 1 )
        {
          ifa_addr = v5->ifa_addr;
          if ( ifa_addr->sa_family == 2 && *(_DWORD *)&ifa_addr->sa_data[2] == 16782022 )
            break;
        }
        v5 = v5->ifa_next;
        if ( !v5 )
          goto LABEL_9;
      }
      self->_utunIndex = if_nametoindex(v5->ifa_name);
      if ( byte_100804E10 == 1 )
      {
        v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v8, "log:format:", 3, CFSTR("network manager utun interface name => %s"), v5->ifa_name);
        objc_release(v8);
        if ( (byte_100804E10 & 1) != 0 )
        {
          v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](
            v9,
            "log:format:",
            3,
            CFSTR("network manager utun interface index => %u"),
            self->_utunIndex);
          objc_release(v9);
        }
      }
    }
LABEL_9:
    freeifaddrs(v10);
  }
  if ( byte_100804E10 == 1 )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v7, "log:format:", 3, CFSTR("network manager lookup utun interface index done"));
    objc_release(v7);
  }
}
