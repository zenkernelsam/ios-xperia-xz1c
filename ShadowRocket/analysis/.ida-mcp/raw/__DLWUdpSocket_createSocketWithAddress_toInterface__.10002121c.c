// +[DLWUdpSocket createSocketWithAddress:toInterface:] @ 0x10002121c size=0x290
int __cdecl +[DLWUdpSocket createSocketWithAddress:toInterface:](id a1, SEL a2, id a3, unsigned int a4)
{
  id v5; // x19
  const sockaddr *v6; // x21
  int sa_family; // w0
  int v9; // w0
  int v10; // w20
  int v11; // w1
  int v12; // w2
  DLWLogger *v13; // x21
  int *v14; // x0
  DLWLogger *v15; // x0
  const __CFString *v16; // x3
  __int64 v18; // [xsp+0h] [xbp-50h]
  int v19; // [xsp+14h] [xbp-3Ch] BYREF
  int v20; // [xsp+18h] [xbp-38h] BYREF
  unsigned int v21; // [xsp+1Ch] [xbp-34h] BYREF

  v5 = objc_retain(a3);
  v21 = a4;
  if ( (unsigned __int64)objc_msgSend(v5, "length") < 0x10 )
    goto LABEL_33;
  v6 = (const sockaddr *)objc_msgSend(objc_retainAutorelease(v5), "bytes");
  sa_family = v6->sa_family;
  if ( sa_family != 30 && sa_family != 2 )
    goto LABEL_33;
  v9 = socket(sa_family, 2, 0);
  v10 = v9;
  if ( v9 == -1 )
    goto LABEL_34;
  if ( fcntl(v9, 4, 4) == -1 )
  {
    if ( byte_100804E10 != 1 )
      goto LABEL_32;
    v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v13 = v15;
    v16 = CFSTR("udp socket error enabling non-blocking IO on socket (fcntl)");
LABEL_30:
    -[DLWLogger log:format:](v15, "log:format:", 3, v16, v18);
    goto LABEL_31;
  }
  v20 = 1;
  if ( setsockopt(v10, 0xFFFF, 4, &v20, 4u) == -1 )
  {
    if ( byte_100804E10 != 1 )
      goto LABEL_32;
    v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v13 = v15;
    v16 = CFSTR("udp socket error enabling address reuse (setsockopt)");
    goto LABEL_30;
  }
  v19 = 1;
  if ( setsockopt(v10, 0xFFFF, 4130, &v19, 4u) == -1 )
  {
    if ( byte_100804E10 != 1 )
      goto LABEL_32;
    v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v13 = v15;
    v16 = CFSTR("udp socket error disabling sigpipe (setsockopt)");
    goto LABEL_30;
  }
  if ( a4 )
  {
    v11 = v6->sa_family == 30 ? 41 : 0;
    v12 = v6->sa_family == 30 ? 125 : 25;
    if ( setsockopt(v10, v11, v12, &v21, 4u) == -1 )
    {
      if ( byte_100804E10 != 1 )
        goto LABEL_32;
      v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v13 = v15;
      v16 = CFSTR("udp socket error bind interface (setsockopt)");
      goto LABEL_30;
    }
  }
  if ( connect(v10, v6, v6->sa_len) < 0 )
  {
    if ( byte_100804E10 == 1 )
    {
      v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v14 = __error();
      -[DLWLogger log:format:](v13, "log:format:", 0, CFSTR("udp socket connect error %s"), strerror(*v14));
LABEL_31:
      objc_release(v13);
    }
LABEL_32:
    close(v10);
LABEL_33:
    v10 = -1;
  }
LABEL_34:
  objc_release(v5);
  return v10;
}