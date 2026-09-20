// -[DLWDoqSocket notifyDidHandshake] @ 0x1001cd280 size=0x268
void __cdecl -[DLWDoqSocket notifyDidHandshake](DLWDoqSocket *self, SEL a2)
{
  DLWDispatchTimer *v3; // x20
  DLWLogger *v4; // x20
  id v5; // x21
  DLWDNSSocketDelegate *v6; // x0
  DLWDNSSocketDelegate *v7; // x20
  OS_dispatch_queue *v8; // x21
  OS_dispatch_queue *v9; // x21
  _QWORD v10[5]; // [xsp+28h] [xbp-98h] BYREF
  _QWORD block[4]; // [xsp+50h] [xbp-70h] BYREF
  id v12; // [xsp+70h] [xbp-50h]
  DLWDoqSocket *v13; // [xsp+78h] [xbp-48h]
  unsigned int v14; // [xsp+84h] [xbp-3Ch]
  __int64 v15; // [xsp+88h] [xbp-38h]

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket handshakeTimer](self, "handshakeTimer"));
  -[DLWDispatchTimer stop](v3, "stop");
  objc_release(v3);
  -[DLWDoqSocket setHandshakeTimer:](self, "setHandshakeTimer:", 0);
  v15 = 0;
  v14 = 0;
  sub_10035E8E4(self->ssl);
  self->flags &= ~0x20u;
  if ( byte_100804E10 == 1 )
  {
    v4 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket server](self, "server"));
    -[DLWLogger log:format:](
      v4,
      "log:format:",
      3,
      CFSTR("dns over quic did handshake server => %@ len => %u alpn => [%.*s]"),
      v5,
      v14,
      v14,
      v15);
    objc_release(v5);
    objc_release(v4);
  }
  -[DLWDoqSocket setUpgraded:](self, "setUpgraded:", 0);
  -[DLWDNSBaseSocket setPending:](self, "setPending:", 0);
  -[DLWDoqSocket setHandshakes:](self, "setHandshakes:", (char *)-[DLWDoqSocket handshakes](self, "handshakes") + 1);
  if ( (self->flags & 0x40) != 0 )
    -[DLWDoqSocket setupHTTP3](self, "setupHTTP3");
  v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket delegate](self, "delegate"));
  v7 = v6;
  if ( v6 && (objc_opt_respondsToSelector(v6, "dnsSocket:didConnectToServer:") & 1) != 0 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_1001CD4E8;
    block[3] = &unk_1007186A0;
    v12 = objc_retain(v7);
    v13 = self;
    dispatch_async((dispatch_queue_t)v8, block);
    objc_release(v8);
    objc_release(v12);
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
  v10[0] = _NSConcreteStackBlock;
  v10[1] = 3254779904LL;
  v10[2] = sub_1001CD548;
  v10[3] = &unk_100718448;
  v10[4] = self;
  dispatch_async((dispatch_queue_t)v9, v10);
  objc_release(v9);
  objc_release(v7);
}