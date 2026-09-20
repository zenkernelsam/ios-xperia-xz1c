// -[DLWDoqSocket lookup:socketFD:address:] @ 0x1001ccc6c size=0x254
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWDoqSocket lookup:socketFD:address:](DLWDoqSocket *self, SEL a2, int a3, int a4, id a5)
{
  __int64 v6; // x22
  id v8; // x19
  DLWLogger *v9; // x23
  id v10; // x24
  DLWLogger *v11; // x23
  id v12; // x24
  void *v13; // x22
  NSData *v14; // x21
  socklen_t v15; // [xsp+1Ch] [xbp-64h] BYREF
  sockaddr v16; // [xsp+20h] [xbp-60h] BYREF
  __int64 v17; // [xsp+30h] [xbp-50h]
  int v18; // [xsp+38h] [xbp-48h]

  v6 = *(_QWORD *)&a3;
  v8 = objc_retain(a5);
  if ( *(_QWORD *)&self->socketFD == __PAIR64__(v6, -1) )
  {
    if ( a4 == -1 )
    {
      -[DLWDoqSocket closeWithReason:](self, "closeWithReason:", CFSTR("connect error"));
    }
    else
    {
      if ( byte_100804E10 == 1 )
      {
        v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v12 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket server](self, "server"));
        -[DLWLogger log:format:](
          v11,
          "log:format:",
          3,
          CFSTR("dns over quic did connect server => %@ state index => %d"),
          v12,
          v6);
        objc_release(v12);
        objc_release(v11);
        LODWORD(v6) = self->stateIndex;
      }
      self->stateIndex = v6 + 1;
      v13 = objc_msgSend(v8, "copy");
      -[DLWDoqSocket setRemoteAddress:](self, "setRemoteAddress:", v13);
      objc_release(v13);
      self->socketFD = a4;
      *(_QWORD *)&v16.sa_len = 0;
      *(_QWORD *)&v16.sa_data[6] = 0;
      v18 = 0;
      v17 = 0;
      v15 = 28;
      if ( (getsockname(a4, &v16, &v15) & 0x80000000) == 0 )
      {
        v14 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v16, v15));
        -[DLWDoqSocket setLocalAddress:](self, "setLocalAddress:", v14);
        objc_release(v14);
      }
      self->flags &= ~0x100u;
      -[DLWDNSBaseSocket setConnected:](self, "setConnected:", 1);
      -[DLWDoqSocket setupTimer](self, "setupTimer");
      -[DLWDoqSocket setupQuic](self, "setupQuic");
      -[DLWDoqSocket setupReadWriteEvent](self, "setupReadWriteEvent");
      -[DLWDoqSocket flushEgress](self, "flushEgress");
    }
  }
  else
  {
    if ( byte_100804E10 == 1 )
    {
      v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v10 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket server](self, "server"));
      -[DLWLogger log:format:](
        v9,
        "log:format:",
        3,
        CFSTR("dns over quic ignore server => %@ state index => %d != %d"),
        v10,
        (unsigned int)self->stateIndex,
        v6);
      objc_release(v10);
      objc_release(v9);
    }
    if ( a4 != -1 )
      close(a4);
  }
  objc_release(v8);
}