// -[DLWKcpSession sendFrameWithStreamId:] @ 0x1001705c4 size=0x22c
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWKcpSession sendFrameWithStreamId:](DLWKcpSession *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x19
  NSMutableDictionary *v5; // x21
  NSNumber *v6; // x22
  void *v7; // x23
  DLWKcpStream *v8; // x21
  NSMutableDictionary *v9; // x22
  NSNumber *v10; // x23
  NSMutableIndexSet *v11; // x21
  DLWSnappyStreamWriter *v12; // x21
  DLWLogger *v13; // x21
  NSString *v14; // x22
  DLWMuxSessionDelegate *v15; // x21
  _BYTE v16[2]; // [xsp+18h] [xbp-38h] BYREF
  __int16 v17; // [xsp+1Ah] [xbp-36h]
  unsigned int v18; // [xsp+1Ch] [xbp-34h]

  v3 = *(_QWORD *)&a3;
  v16[0] = -[DLWKcpSession kcpVersion](self, "kcpVersion");
  v16[1] = 0;
  v17 = 0;
  v18 = v3;
  if ( -[DLWKcpSession kcpVersion](self, "kcpVersion") == 2 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession streams](self, "streams"));
    v6 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v3));
    v7 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v6));
    objc_release(v7);
    objc_release(v6);
    objc_release(v5);
    if ( !v7 )
    {
      v8 = objc_alloc_init(&OBJC_CLASS___DLWKcpStream);
      v9 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession streams](self, "streams"));
      v10 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v3));
      -[NSMutableDictionary setObject:forKeyedSubscript:](v9, "setObject:forKeyedSubscript:", v8, v10);
      objc_release(v10);
      objc_release(v9);
      objc_release(v8);
    }
  }
  v11 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession streamIds](self, "streamIds"));
  -[NSMutableIndexSet addIndex:](v11, "addIndex:", (unsigned int)v3);
  objc_release(v11);
  if ( -[DLWKcpSession nocomp](self, "nocomp") )
  {
    -[DLWKcpSession kcpSend:length:](self, "kcpSend:length:", v16, 8);
  }
  else
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession writer](self, "writer"));
    -[DLWSnappyStreamWriter input:length:](v12, "input:length:", v16, 8);
    objc_release(v12);
  }
  if ( byte_100804E10 == 1 )
  {
    v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v14 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](v13, "log:format:", 3, CFSTR("kcp session <%@> open stream id => %u"), v14, v18);
    objc_release(v14);
    objc_release(v13);
  }
  if ( -[DLWMuxSession handshaked](self, "handshaked") )
  {
    v15 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
    -[DLWMuxSessionDelegate muxSession:didHandshakeWithStreamId:](v15, "muxSession:didHandshakeWithStreamId:", self, v3);
    objc_release(v15);
  }
}