// -[DLWDNSIPv6Probe connectToIPv6Address:] @ 0x10018c3e0
bool __cdecl -[DLWDNSIPv6Probe connectToIPv6Address:](DLWDNSIPv6Probe *self, SEL a2, id a3)
{
  id v3; // x19
  const sockaddr *v4; // x20
  int v5; // w0
  int v6; // w21
  int v7; // w22
  bool v8; // w20
  DLWLogger *v9; // x21
  int *v10; // x0
  DLWLogger *v11; // x20
  int *v12; // x0
  __int64 v14; // [xsp+0h] [xbp-40h]
  __int128 v15; // [xsp+10h] [xbp-30h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(+[DLWSocketAddress address6WithHost:port:](&OBJC_CLASS___DLWSocketAddress, "address6WithHost:port:", a3, 443));
  v4 = (const sockaddr *)objc_msgSend(objc_retainAutorelease(v3), "bytes");
  v5 = socket(30, 1, 0);
  if ( v5 == -1 )
  {
    if ( byte_100804E10 == 1 )
    {
      v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v12 = __error();
      -[DLWLogger log:format:](v11, "log:format:", 3, CFSTR("dns tunnel test ipv6 error => %s"), strerror(*v12));
      objc_release(v11);
    }
    v8 = 0;
  }
  else
  {
    v6 = v5;
    v15 = xmmword_10055FDD0;
    setsockopt(v5, 0xFFFF, 4101, &v15, 0x10u);
    v7 = connect(v6, v4, 0x1Cu);
    close(v6);
    v8 = v7 == 0;
    if ( v7 )
    {
      if ( byte_100804E10 )
      {
        v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v10 = __error();
        -[DLWLogger log:format:](v9, "log:format:", 3, CFSTR("dns tunnel test ipv6 error => %s"), strerror(*v10));
LABEL_10:
        objc_release(v9);
      }
    }
    else if ( byte_100804E10 )
    {
      v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v9, "log:format:", 3, CFSTR("dns tunnel test ipv6 successfully"), v14);
      goto LABEL_10;
    }
  }
  objc_release(v3);
  return v8;
}
