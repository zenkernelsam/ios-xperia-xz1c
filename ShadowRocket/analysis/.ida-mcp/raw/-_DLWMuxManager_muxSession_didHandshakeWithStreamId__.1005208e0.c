// -[DLWMuxManager muxSession:didHandshakeWithStreamId:] @ 0x1005208e0 size=0x120
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMuxManager muxSession:didHandshakeWithStreamId:](DLWMuxManager *self, SEL a2, id a3, unsigned int a4)
{
  void *v4; // x21
  __int64 v5; // x20
  void *v6; // x19
  __int64 v7; // x0
  void *v8; // x20
  __int64 v9; // x0
  __int64 v10; // x0

  v5 = *(_QWORD *)&a4;
  v6 = (void *)sub_10000E158((int)self, (int)a2, a3);
  if ( v6 )
  {
    if ( byte_100804E10 == 1 )
    {
      v7 = sub_10000E1C4(
             -[DLWLogger log:format:](
               objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance")),
               "log:format:",
               3,
               CFSTR("mux session <%@> handshake stream id => %u"),
               objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "sessionId")),
               v5));
      sub_10000E188(v7);
    }
    v8 = objc_retainAutoreleasedReturnValue(
           objc_msgSend(
             objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "connections")),
             "objectForKeyedSubscript:",
             objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v5))));
    v9 = sub_10000E188(v8);
    v10 = sub_10000E16C(v9);
    if ( v8 )
      v10 = sub_10000E16C(objc_msgSend(v8, "handshakeToAddress:", objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "address"))));
    sub_10000E1A0(v10);
  }
  objc_release(v6);
}