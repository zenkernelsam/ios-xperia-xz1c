// -[DLWGostSession tcpSocket:didReadData:withTag:] @ 0x10014fd18 size=0x738
void __cdecl -[DLWGostSession tcpSocket:didReadData:withTag:](
        DLWGostSession *self,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5)
{
  id v8; // x19
  NSData *v9; // x0
  NSData *v10; // x20
  unsigned __int64 v11; // x2
  double v12; // d0
  void *v13; // x0
  __int64 v14; // x3
  DLWMuxSessionDelegate *v15; // x23
  DLWMuxSessionDelegate *v16; // x22
  int v17; // w22
  DLWMuxSessionDelegate *v18; // x22
  NSString *v19; // x21
  NSData *v20; // x21
  _BYTE *v21; // x0
  __int64 v22; // x24
  unsigned __int64 v23; // x22
  DLWLogger *v24; // x22
  NSString *v25; // x21
  DLWLogger *v26; // x0
  DLWMuxSessionDelegate *v27; // x22
  DLWLogger *v28; // x23
  NSString *v29; // x21
  DLWNetworkUsage *v30; // x21
  __int64 v31; // [xsp+8h] [xbp-78h]
  __int64 v32; // [xsp+10h] [xbp-70h]
  unsigned int v33; // [xsp+18h] [xbp-68h] BYREF
  char v34; // [xsp+1Fh] [xbp-61h] BYREF
  __int128 v35; // [xsp+20h] [xbp-60h] BYREF
  __int128 v36; // [xsp+30h] [xbp-50h]
  __int64 v37; // [xsp+40h] [xbp-40h]

  v8 = objc_retain(a3);
  v9 = (NSData *)objc_retain(a4);
  v10 = v9;
  if ( a5 > 5 )
  {
    if ( a5 <= 8 )
    {
      if ( a5 != 6 )
      {
        if ( a5 != 7 )
        {
          -[NSData getBytes:range:](v9, "getBytes:range:", &v35, 0, 2);
          v11 = bswap32((unsigned __int16)v35) >> 16;
          v12 = -1.0;
          v13 = v8;
          v14 = 10;
LABEL_50:
          objc_msgSend(v13, "readDataToLength:withTimeout:tag:", v11, v14, v12);
          goto LABEL_55;
        }
        -[NSData getBytes:range:](v9, "getBytes:range:", &v35, 0, 2);
        v11 = bswap32((unsigned __int16)v35) >> 16;
LABEL_30:
        v12 = -1.0;
        v13 = v8;
        v14 = 9;
        goto LABEL_50;
      }
      v21 = -[NSData bytes](objc_retainAutorelease(v9), "bytes");
      v22 = *v21 & 0xF;
      v23 = v21[1] & 0x7F;
      if ( (*v21 & 7) != 0 )
      {
        if ( (_DWORD)v22 == 9 )
        {
          if ( (v21[1] & 0x7F) != 0 )
          {
            v12 = -1.0;
            v13 = v8;
            v11 = v23;
            v14 = 11;
            goto LABEL_50;
          }
          goto LABEL_26;
        }
        if ( (_DWORD)v23 == 126 )
        {
          v12 = -1.0;
          v13 = v8;
          v11 = 2;
          v14 = 7;
          goto LABEL_50;
        }
        if ( (v21[1] & 0x7F) != 0 )
        {
          v11 = v21[1] & 0x7F;
          goto LABEL_30;
        }
LABEL_39:
        v12 = -1.0;
        v13 = v8;
        v11 = 2;
        v14 = 6;
        goto LABEL_50;
      }
      if ( byte_100804E10 == 1 )
      {
        v28 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v29 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](
          v28,
          "log:format:",
          0,
          CFSTR("gost session <%@> close opcode => %u length => %d"),
          v29,
          v22,
          v23);
        objc_release(v29);
        v26 = v28;
        goto LABEL_53;
      }
LABEL_54:
      objc_msgSend(v8, "disconnect");
      goto LABEL_55;
    }
    if ( (unsigned __int64)(a5 - 9) < 2 )
    {
      if ( self->decryptor )
      {
        v37 = 0;
        v35 = 0u;
        v36 = 0u;
        sub_1000C1680(&v35, -[NSData bytes](objc_retainAutorelease(v9), "bytes"), -[NSData length](v9, "length"));
        sub_10017B7B0((int)self->decryptor, (int)&v35);
        -[DLWGostSession parseMuxBuffer:length:](self, "parseMuxBuffer:length:", v37, (_QWORD)v36);
        sub_1000C153C(&v35);
      }
      else
      {
        -[DLWGostSession parseMuxBuffer:length:](
          self,
          "parseMuxBuffer:length:",
          -[NSData bytes](objc_retainAutorelease(v9), "bytes"),
          -[NSData length](v9, "length"));
      }
      if ( a5 != 10 )
        goto LABEL_39;
      goto LABEL_54;
    }
    if ( a5 == 11 )
    {
LABEL_26:
      v20 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &unk_10055FAA3, 2));
      objc_release(v10);
      objc_msgSend(v8, "writeData:withTimeout:tag:", v20, -1, -1.0);
      objc_msgSend(v8, "readDataToLength:withTimeout:tag:", 2, 6, -1.0);
      v10 = v20;
      goto LABEL_55;
    }
    goto LABEL_35;
  }
  if ( a5 <= 3 )
  {
    if ( (unsigned __int64)(a5 - 2) >= 2 )
    {
      if ( a5 != 1 )
      {
LABEL_35:
        if ( byte_100804E10 != 1 )
          goto LABEL_54;
        v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v25 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](v24, "log:format:", 3, CFSTR("gost session <%@> invalid data"), v25, v31, v32);
LABEL_45:
        objc_release(v25);
        v26 = v24;
LABEL_53:
        objc_release(v26);
        goto LABEL_54;
      }
      v34 = 0;
      -[NSData getBytes:range:](v9, "getBytes:range:", &v34, 1, 1);
      LODWORD(v35) = 0;
      -[NSData getBytes:range:](v10, "getBytes:range:", &v35, 2, 2);
      v33 = 0;
      -[NSData getBytes:range:](v10, "getBytes:range:", &v33, 4, 4);
      -[DLWMuxSession setStreamId:](self, "setStreamId:", v33);
      v11 = (unsigned int)v35;
      if ( (_DWORD)v35 )
      {
        v12 = -1.0;
        v13 = v8;
        if ( v34 == 1 )
          v14 = 3;
        else
          v14 = 2;
        goto LABEL_50;
      }
      if ( v34 == 1 )
      {
        v27 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
        -[DLWMuxSessionDelegate muxSession:didDisconnectWithStreamId:](
          v27,
          "muxSession:didDisconnectWithStreamId:",
          self,
          -[DLWMuxSession streamId](self, "streamId"));
        objc_release(v27);
      }
    }
    else
    {
      v15 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
      -[DLWMuxSessionDelegate muxSession:didReadData:withStreamId:](
        v15,
        "muxSession:didReadData:withStreamId:",
        self,
        v10,
        -[DLWMuxSession streamId](self, "streamId"));
      objc_release(v15);
      if ( a5 == 3 )
      {
        v16 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
        -[DLWMuxSessionDelegate muxSession:didDisconnectWithStreamId:](
          v16,
          "muxSession:didDisconnectWithStreamId:",
          self,
          -[DLWMuxSession streamId](self, "streamId"));
LABEL_10:
        objc_release(v16);
        goto LABEL_55;
      }
    }
    v12 = -1.0;
    v13 = v8;
    v11 = 8;
    v14 = 1;
    goto LABEL_50;
  }
  if ( a5 == 4 )
  {
    v37 = 0;
    v35 = 0u;
    v36 = 0u;
    sub_1000C1680(&v35, -[NSData bytes](objc_retainAutorelease(v9), "bytes"), -[NSData length](v9, "length"));
    sub_10017B7B0((int)self->decryptor, (int)&v35);
    -[DLWGostSession parseMuxBuffer:length:](self, "parseMuxBuffer:length:", v37, (_QWORD)v36);
    sub_1000C153C(&v35);
    v11 = sub_10017B9A8(self->decryptor);
    v12 = -1.0;
    if ( v11 )
    {
      v13 = v8;
      v14 = 4;
      goto LABEL_50;
    }
    objc_msgSend(v8, "readDataWithTimeout:buffer:bufferOffset:maxLength:tag:", 0, 0, 4096, 4, -1.0);
  }
  else
  {
    v17 = llhttp_execute(
            &self->parser,
            -[NSData bytes](objc_retainAutorelease(v9), "bytes"),
            -[NSData length](v9, "length"));
    if ( -[DLWGostSession wsHandshake](self, "wsHandshake") != 2 )
    {
      if ( (v17 == 21 || !v17) && -[DLWGostSession wsHandshake](self, "wsHandshake") != 1 )
      {
        objc_msgSend(v8, "readDataWithTimeout:tag:", 5, -1.0);
        goto LABEL_55;
      }
      if ( byte_100804E10 != 1 )
        goto LABEL_54;
      v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v25 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v24,
        "log:format:",
        0,
        CFSTR("gost session <%@> handshake error => %.*s"),
        v25,
        -[NSData length](v10, "length"),
        -[NSData bytes](objc_retainAutorelease(v10), "bytes"));
      goto LABEL_45;
    }
    if ( -[DLWGostSession usingTrojan](self, "usingTrojan") )
      -[DLWGostSession sendTrojanUserHash](self, "sendTrojanUserHash");
    -[DLWMuxSession setHandshaked:](self, "setHandshaked:", 1);
    v18 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
    -[DLWMuxSessionDelegate muxSessionDidHandshake:](v18, "muxSessionDidHandshake:", self);
    objc_release(v18);
    objc_msgSend(v8, "readDataToLength:withTimeout:tag:", 2, 6, -1.0);
    if ( byte_100804E10 == 1 )
    {
      v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v19 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWMuxSessionDelegate log:format:](v16, "log:format:", 3, CFSTR("gost session <%@> handshake success"), v19);
      objc_release(v19);
      goto LABEL_10;
    }
  }
LABEL_55:
  v30 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage proxyInBytes:](v30, "proxyInBytes:", -[NSData length](v10, "length"));
  objc_release(v30);
  objc_release(v10);
  objc_release(v8);
}