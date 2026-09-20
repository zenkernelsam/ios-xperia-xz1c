// -[DLWIcmpTunnel doReceiveWithSocketFD:] @ 0x1000470b0 size=0x3bc
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWIcmpTunnel doReceiveWithSocketFD:](DLWIcmpTunnel *self, SEL a2, int a3)
{
  __int64 v3; // x20
  ssize_t v5; // x0
  ssize_t v6; // x21
  char *v7; // x2
  char *v8; // x2
  NSData *v9; // x21
  NSMutableDictionary *v10; // x23
  void *v11; // x22
  __int64 v12; // x23
  NSMutableDictionary *v13; // x23
  void *v14; // x23
  void *v15; // x24
  NSMutableDictionary *v16; // x23
  __int64 v17; // x23
  NSMutableDictionary *v18; // x23
  void *v19; // x23
  void *v20; // x24
  socklen_t v21; // [xsp+4h] [xbp-109Ch] BYREF
  sockaddr v22; // [xsp+8h] [xbp-1098h] BYREF
  __int64 v23; // [xsp+18h] [xbp-1088h]
  int v24; // [xsp+20h] [xbp-1080h]
  char v25[46]; // [xsp+2Ah] [xbp-1076h] BYREF
  _BYTE v26[4096]; // [xsp+58h] [xbp-1048h] BYREF

  v3 = *(_QWORD *)&a3;
  *(_QWORD *)&v22.sa_len = 0;
  *(_QWORD *)&v22.sa_data[6] = 0;
  v24 = 0;
  v23 = 0;
  v21 = 0;
  v5 = recvfrom(a3, v26, 0x1000u, 0, &v22, &v21);
  v6 = v5;
  if ( v5 >= 1 )
  {
    if ( v22.sa_family == 2 )
    {
      if ( -[DLWIcmpTunnel bytesAvailable](self, "bytesAvailable") <= v5 )
        v7 = 0;
      else
        v7 = (char *)-[DLWIcmpTunnel bytesAvailable](self, "bytesAvailable") - v6;
      -[DLWIcmpTunnel setBytesAvailable:](self, "setBytesAvailable:", v7);
      v9 = objc_retainAutoreleasedReturnValue(
             +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
               &OBJC_CLASS___NSData,
               "dataWithBytesNoCopy:length:freeWhenDone:",
               &v22.sa_data[2],
               4,
               0));
      v10 = objc_retainAutoreleasedReturnValue(-[DLWIcmpTunnel headers](self, "headers"));
      v11 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v10, "objectForKeyedSubscript:", v9));
      objc_release(v10);
      if ( v11 )
      {
        v12 = (__int64)objc_msgSend(v11, "count");
        objc_msgSend(v11, "setCount:", v12 - 1);
        if ( v12 <= 1 )
        {
          v13 = objc_retainAutoreleasedReturnValue(-[DLWIcmpTunnel headers](self, "headers"));
          -[NSMutableDictionary removeObjectForKey:](v13, "removeObjectForKey:", v9);
          objc_release(v13);
        }
        v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "data"));
        v15 = objc_msgSend(v14, "mutableCopy");
        objc_release(v14);
        objc_msgSend(v15, "appendBytes:length:", v26, v21);
        -[DLWIcmpTunnel mangleIcmpPacket:](self, "mangleIcmpPacket:", v15);
        objc_release(v15);
      }
      else
      {
        inet_ntop(2, &v22.sa_data[2], v25, 0x10u);
      }
      if ( !-[DLWIcmpTunnel bytesAvailable](self, "bytesAvailable") )
      {
LABEL_23:
        -[DLWIcmpTunnel resumeSource:](self, "resumeSource:", v3);
LABEL_27:
        objc_release(v11);
        objc_release(v9);
        return;
      }
    }
    else
    {
      if ( -[DLWIcmpTunnel bytesAvailable6](self, "bytesAvailable6") <= v5 )
        v8 = 0;
      else
        v8 = (char *)-[DLWIcmpTunnel bytesAvailable6](self, "bytesAvailable6") - v6;
      -[DLWIcmpTunnel setBytesAvailable6:](self, "setBytesAvailable6:", v8);
      v9 = objc_retainAutoreleasedReturnValue(
             +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
               &OBJC_CLASS___NSData,
               "dataWithBytesNoCopy:length:freeWhenDone:",
               &v22.sa_data[6],
               16,
               0));
      v16 = objc_retainAutoreleasedReturnValue(-[DLWIcmpTunnel headers](self, "headers"));
      v11 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v16, "objectForKeyedSubscript:", v9));
      objc_release(v16);
      if ( v11 )
      {
        v17 = (__int64)objc_msgSend(v11, "count");
        objc_msgSend(v11, "setCount:", v17 - 1);
        if ( v17 <= 1 )
        {
          v18 = objc_retainAutoreleasedReturnValue(-[DLWIcmpTunnel headers](self, "headers"));
          -[NSMutableDictionary removeObjectForKey:](v18, "removeObjectForKey:", v9);
          objc_release(v18);
        }
        v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "data"));
        v20 = objc_msgSend(v19, "mutableCopy");
        objc_release(v19);
        objc_msgSend(v20, "appendBytes:length:", v26, v21);
        -[DLWIcmpTunnel mangleIcmp6Packet:](self, "mangleIcmp6Packet:", v20);
        objc_release(v20);
      }
      else
      {
        inet_ntop(30, &v22.sa_data[6], v25, 0x2Eu);
      }
      if ( !-[DLWIcmpTunnel bytesAvailable6](self, "bytesAvailable6") )
        goto LABEL_23;
    }
    -[DLWIcmpTunnel doReceiveWithSocketFD:](self, "doReceiveWithSocketFD:", v3);
    goto LABEL_27;
  }
  if ( !v5 || *__error() == 35 || *__error() == 35 )
  {
    -[DLWIcmpTunnel resumeSource:](self, "resumeSource:", v3);
  }
  else if ( v22.sa_family == 2 )
  {
    -[DLWIcmpTunnel setBytesAvailable:](self, "setBytesAvailable:", 0);
  }
  else
  {
    -[DLWIcmpTunnel setBytesAvailable6:](self, "setBytesAvailable6:", 0);
  }
}