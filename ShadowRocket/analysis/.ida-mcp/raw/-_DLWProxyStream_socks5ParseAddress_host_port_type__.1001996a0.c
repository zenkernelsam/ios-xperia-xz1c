// -[DLWProxyStream socks5ParseAddress:host:port:type:] @ 0x1001996a0
unsigned __int64 __cdecl -[DLWProxyStream socks5ParseAddress:host:port:type:](
        DLWProxyStream *self,
        SEL a2,
        id a3,
        id *a4,
        unsigned __int16 *a5,
        char *a6)
{
  id v10; // x19
  unsigned __int16 *v11; // x23
  int v12; // w8
  unsigned __int64 v13; // x24
  __int64 v14; // x25
  DLWLogger *v15; // x20
  NSNumber *v16; // x21
  __int64 v18; // [xsp+8h] [xbp-88h]
  unsigned __int8 v19; // [xsp+19h] [xbp-77h] BYREF
  char v20[46]; // [xsp+1Ah] [xbp-76h] BYREF

  v10 = objc_retain(a3);
  v19 = 0;
  v11 = (unsigned __int16 *)objc_msgSend(objc_retainAutorelease(v10), "bytes");
  objc_msgSend(v10, "getBytes:range:", &v19, 3, 1);
  v12 = v19;
  if ( a6 )
    *a6 = v19;
  if ( v12 == 4 )
  {
    if ( (unsigned __int64)objc_msgSend(v10, "length") > 0x15 )
    {
      inet_ntop(30, v11 + 2, v20, 0x2Eu);
      *a5 = bswap32(v11[10]) >> 16;
      *a4 = objc_autorelease(objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v20)));
      v13 = 22;
      goto LABEL_18;
    }
    goto LABEL_12;
  }
  if ( v12 == 3 )
  {
    v14 = *((unsigned __int8 *)v11 + 4);
    if ( *((_BYTE *)v11 + 4) )
    {
      v13 = v14 + 7;
      if ( (unsigned __int64)objc_msgSend(v10, "length") >= v14 + 7 )
      {
        *a5 = bswap32(*(unsigned __int16 *)((char *)v11 + (unsigned int)v14 + 5)) >> 16;
        *a4 = objc_autorelease(
                objc_retainAutoreleasedReturnValue(
                  +[NSString stringWithFormat:](
                    &OBJC_CLASS___NSString,
                    "stringWithFormat:",
                    CFSTR("%.*s"),
                    v14,
                    (char *)v11 + 5)));
        goto LABEL_18;
      }
    }
    goto LABEL_12;
  }
  if ( v12 != 1 )
  {
    if ( byte_100804E10 == 1 )
    {
      v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v16 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      -[DLWLogger log:format:](v15, "log:format:", 3, CFSTR("proxy stream <%@> invalid address type"), v16, v18);
      goto LABEL_16;
    }
LABEL_17:
    v13 = 0;
    goto LABEL_18;
  }
  if ( (unsigned __int64)objc_msgSend(v10, "length") <= 9 )
  {
LABEL_12:
    if ( byte_100804E10 == 1 )
    {
      v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v16 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      -[DLWLogger log:format:](
        v15,
        "log:format:",
        3,
        CFSTR("proxy stream <%@> invalid address length => %ld"),
        v16,
        objc_msgSend(v10, "length"));
LABEL_16:
      objc_release(v16);
      objc_release(v15);
      goto LABEL_17;
    }
    goto LABEL_17;
  }
  inet_ntop(2, v11 + 2, v20, 0x10u);
  *a5 = bswap32(v11[4]) >> 16;
  *a4 = objc_autorelease(objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v20)));
  v13 = 10;
LABEL_18:
  objc_release(v10);
  return v13;
}
