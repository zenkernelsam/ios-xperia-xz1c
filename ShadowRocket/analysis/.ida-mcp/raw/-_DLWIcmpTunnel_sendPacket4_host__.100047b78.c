// -[DLWIcmpTunnel sendPacket4:host:] @ 0x100047b78 size=0x2dc
void __cdecl -[DLWIcmpTunnel sendPacket4:host:](DLWIcmpTunnel *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  ssize_t v8; // x0
  ssize_t v9; // x23
  NSData *v10; // x22
  NSMutableDictionary *v11; // x25
  DLWIcmpHeader *v12; // x24
  int *v13; // x0
  char *v14; // x0
  char *v15; // x22
  DLWLogger *v16; // x23
  NSData *v17; // x25
  NSMutableDictionary *v18; // x21
  DLWLogger *v19; // x21
  sockaddr v20; // [xsp+18h] [xbp-58h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  *(_QWORD *)&v20.sa_len = 512;
  *(_QWORD *)&v20.sa_data[6] = 0;
  *(_DWORD *)&v20.sa_data[2] = *((_DWORD *)objc_msgSend(objc_retainAutorelease(v6), "bytes") + 4);
  if ( v7 )
    inet_pton(2, (const char *)objc_msgSend(objc_retainAutorelease(v7), "UTF8String"), &v20.sa_data[2]);
  v20.sa_len = 16;
  *(_WORD *)v20.sa_data = 0;
  v8 = sendto(
         -[DLWIcmpTunnel socketFD](self, "socketFD"),
         (char *)objc_msgSend(objc_retainAutorelease(v6), "bytes") + 20,
         (size_t)objc_msgSend(v6, "length") - 20,
         0,
         &v20,
         0x10u);
  if ( v8 < 1 )
  {
    v13 = __error();
    v14 = strerror(*v13);
    if ( byte_100804E10 == 1 )
    {
      v15 = v14;
      v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](
        v16,
        "log:format:",
        0,
        CFSTR("icmp tunnel ipv4 send error %s => %s"),
        inet_ntoa(*(in_addr *)&v20.sa_data[2]),
        v15);
      objc_release(v16);
    }
    -[DLWIcmpTunnel unreachableIcmpPacket:](self, "unreachableIcmpPacket:", v6);
  }
  else
  {
    v9 = v8;
    v10 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v20.sa_data[2], 4));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWIcmpTunnel headers](self, "headers"));
    v12 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v11, "objectForKeyedSubscript:", v10));
    objc_release(v11);
    if ( v12 )
    {
      -[DLWIcmpHeader setCount:](v12, "setCount:", (char *)-[DLWIcmpHeader count](v12, "count") + 1);
    }
    else
    {
      v17 = objc_retainAutoreleasedReturnValue(
              +[NSData dataWithBytes:length:](
                &OBJC_CLASS___NSData,
                "dataWithBytes:length:",
                objc_msgSend(objc_retainAutorelease(v6), "bytes"),
                20));
      v12 = -[DLWIcmpHeader initWithData:](objc_alloc(&OBJC_CLASS___DLWIcmpHeader), "initWithData:", v17);
      v18 = objc_retainAutoreleasedReturnValue(-[DLWIcmpTunnel headers](self, "headers"));
      -[NSMutableDictionary setObject:forKeyedSubscript:](v18, "setObject:forKeyedSubscript:", v12, v10);
      objc_release(v18);
      objc_release(v17);
    }
    if ( byte_100804E10 == 1 )
    {
      v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v19, "log:format:", 3, CFSTR("icmp tunnel ipv4 sendto ok => %zd"), v9);
      objc_release(v19);
    }
    objc_release(v12);
    objc_release(v10);
  }
  objc_release(v7);
  objc_release(v6);
}