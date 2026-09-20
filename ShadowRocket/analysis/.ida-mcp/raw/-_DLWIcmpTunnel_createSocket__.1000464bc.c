// -[DLWIcmpTunnel createSocket:] @ 0x1000464bc size=0x1c8
int __cdecl -[DLWIcmpTunnel createSocket:](DLWIcmpTunnel *self, SEL a2, int a3)
{
  int v4; // w2
  int v5; // w0
  int v6; // w19
  DLWLogger *v7; // x0
  DLWLogger *v8; // x20
  const __CFString *v9; // x3
  DLWLogger *v10; // x19
  int *v11; // x0
  int v13; // [xsp+8h] [xbp-18h] BYREF
  int v14; // [xsp+Ch] [xbp-14h] BYREF

  if ( a3 == 2 )
    v4 = 1;
  else
    v4 = 58;
  v5 = socket(a3, 2, v4);
  if ( v5 == -1 )
  {
    if ( byte_100804E10 == 1 )
    {
      v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v11 = __error();
      -[DLWLogger log:format:](v10, "log:format:", 3, CFSTR("Error create socket (%s)"), strerror(*v11));
      objc_release(v10);
    }
    return -1;
  }
  v6 = v5;
  if ( fcntl(v5, 4, 4) == -1 )
  {
    if ( byte_100804E10 == 1 )
    {
      v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v8 = v7;
      v9 = CFSTR("Error enabling non-blocking IO on socket (fcntl)");
      goto LABEL_16;
    }
LABEL_17:
    close(v6);
    return -1;
  }
  v14 = 1;
  if ( setsockopt(v6, 0xFFFF, 4, &v14, 4u) == -1 )
  {
    if ( byte_100804E10 == 1 )
    {
      v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v8 = v7;
      v9 = CFSTR("Error enabling address reuse (setsockopt)");
      goto LABEL_16;
    }
    goto LABEL_17;
  }
  v13 = 1;
  if ( setsockopt(v6, 0xFFFF, 4130, &v13, 4u) == -1 )
  {
    if ( byte_100804E10 == 1 )
    {
      v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v8 = v7;
      v9 = CFSTR("Error enabling address nosigpipe (setsockopt)");
LABEL_16:
      -[DLWLogger log:format:](v7, "log:format:", 0, v9);
      objc_release(v8);
      goto LABEL_17;
    }
    goto LABEL_17;
  }
  return v6;
}