// -[DLWMieruSession doReceiveDataWithSocket:] @ 0x1000a08d0 size=0x23c
void __cdecl -[DLWMieruSession doReceiveDataWithSocket:](DLWMieruSession *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x0
  __int64 v6; // x28
  __int64 v7; // x3
  __int64 v8; // x0
  unsigned __int64 v9; // x23
  NSData *v10; // x22
  DLWNetworkUsage *v11; // x24
  void *v12; // x0
  bool v13; // w24
  int *v14; // x0
  NSString *v15; // x22
  unsigned __int64 v16; // x0
  _BYTE v17[65535]; // [xsp+11h] [xbp-1005Fh] BYREF

  v4 = objc_retain(a3);
  if ( -[DLWMieruSession closed](self, "closed") )
    goto LABEL_24;
  bzero(v17, 0xFFFFu);
  v5 = objc_msgSend(v4, "bytesAvailable");
  if ( (unsigned __int64)v5 >= 0xFFFF )
    v6 = 0xFFFF;
  else
    v6 = (__int64)v5;
  do
  {
    if ( v6 )
      v7 = v6;
    else
      v7 = 0xFFFF;
    v8 = (__int64)objc_msgSend(v4, "recvBuffer:maxLength:", v17, v7);
    v9 = v8;
    if ( v8 < 1 )
    {
      if ( !v8 || *__error() == 35 || *__error() == 35 )
      {
        objc_msgSend(v4, "setBytesAvailable:", 0);
        goto LABEL_23;
      }
      v14 = __error();
      v15 = objc_retainAutoreleasedReturnValue(
              +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("mieru udp recv error => %s"),
                strerror(*v14)));
      continue;
    }
    v10 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v17, v8));
    v11 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage proxyInBytes:](v11, "proxyInBytes:", -[NSData length](v10, "length"));
    objc_release(v11);
    -[DLWMieruSession parseDatagramSegment:](self, "parseDatagramSegment:", v10);
    v12 = objc_msgSend(v4, "bytesAvailable");
    v13 = (unsigned __int64)v12 <= v9;
    if ( (unsigned __int64)v12 > v9 )
    {
      objc_msgSend(v4, "setBytesAvailable:", (char *)objc_msgSend(v4, "bytesAvailable") - v9);
      v16 = (unsigned __int64)objc_msgSend(v4, "bytesAvailable");
      v6 = v16 >= 0xFFFF ? 0xFFFFLL : v16;
    }
    else
    {
      objc_msgSend(v4, "setBytesAvailable:", 0);
    }
    objc_release(v10);
    v15 = 0;
    if ( v13 )
      break;
  }
  while ( !v15 );
  if ( v15 )
  {
    -[DLWMieruSession closeWithReason:](self, "closeWithReason:", v15);
    objc_release(v15);
    goto LABEL_24;
  }
LABEL_23:
  objc_msgSend(v4, "resumeReadSource");
LABEL_24:
  objc_release(v4);
}