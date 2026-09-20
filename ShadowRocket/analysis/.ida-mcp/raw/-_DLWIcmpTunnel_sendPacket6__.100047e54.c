// -[DLWIcmpTunnel sendPacket6:] @ 0x100047e54 size=0x24c
void __cdecl -[DLWIcmpTunnel sendPacket6:](DLWIcmpTunnel *self, SEL a2, id a3)
{
  id v4; // x19
  ssize_t v5; // x0
  ssize_t v6; // x22
  NSData *v7; // x20
  NSMutableDictionary *v8; // x24
  DLWIcmpHeader *v9; // x23
  int *v10; // x0
  NSData *v11; // x24
  NSMutableDictionary *v12; // x21
  DLWLogger *v13; // x21
  _DWORD v14[7]; // [xsp+14h] [xbp-5Ch] BYREF

  v4 = objc_retain(a3);
  memset(&v14[1], 0, 24);
  *(_OWORD *)&v14[2] = *(_OWORD *)((char *)objc_msgSend(objc_retainAutorelease(v4), "bytes") + 24);
  v14[0] = 7708;
  v5 = sendto(
         -[DLWIcmpTunnel socketFD6](self, "socketFD6"),
         (char *)objc_msgSend(objc_retainAutorelease(v4), "bytes") + 40,
         (size_t)objc_msgSend(v4, "length") - 40,
         0,
         (const sockaddr *)v14,
         0x1Cu);
  if ( v5 >= 1 )
  {
    v6 = v5;
    v7 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v14[2], 16));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWIcmpTunnel headers](self, "headers"));
    v9 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v8, "objectForKeyedSubscript:", v7));
    objc_release(v8);
    if ( v9 )
    {
      -[DLWIcmpHeader setCount:](v9, "setCount:", (char *)-[DLWIcmpHeader count](v9, "count") + 1);
    }
    else
    {
      v11 = objc_retainAutoreleasedReturnValue(
              +[NSData dataWithBytes:length:](
                &OBJC_CLASS___NSData,
                "dataWithBytes:length:",
                objc_msgSend(objc_retainAutorelease(v4), "bytes"),
                40));
      v9 = -[DLWIcmpHeader initWithData:](objc_alloc(&OBJC_CLASS___DLWIcmpHeader), "initWithData:", v11);
      v12 = objc_retainAutoreleasedReturnValue(-[DLWIcmpTunnel headers](self, "headers"));
      -[NSMutableDictionary setObject:forKeyedSubscript:](v12, "setObject:forKeyedSubscript:", v9, v7);
      objc_release(v12);
      objc_release(v11);
    }
    if ( byte_100804E10 == 1 )
    {
      v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v13, "log:format:", 3, CFSTR("icmp tunnel ipv6 send ok => %zd"), v6);
      objc_release(v13);
    }
    objc_release(v9);
    goto LABEL_10;
  }
  if ( byte_100804E10 == 1 )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v10 = __error();
    -[NSData log:format:](v7, "log:format:", 0, CFSTR("icmp tunnel ipv6 send error => %s"), strerror(*v10));
LABEL_10:
    objc_release(v7);
  }
  objc_release(v4);
}