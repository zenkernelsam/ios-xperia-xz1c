// -[DLWDohSocket cleanup] @ 0x1001a61c8 size=0x2b8
void __cdecl -[DLWDohSocket cleanup](DLWDohSocket *self, SEL a2)
{
  DLWBackend *v3; // x20
  DLWBackend *v4; // x20
  int flags; // w8
  DLWChainSocket *v6; // x20
  DLWChainSocket *v7; // x20
  DLWChainSocket *v8; // x20
  NSMutableArray *v9; // x20
  void *v10; // x21
  NSMutableArray *v11; // x20
  DLWDispatchTimer *v12; // x20
  nghttp2_session *session; // x0
  DLWDoqSocket *v14; // x0
  DLWDoqSocket *v15; // x20
  DLWDNSSocketDelegate *v16; // x21
  DLWDoqSocket *v17; // x20
  doh_request *head; // x0
  doh_request *var0; // x21
  NSMutableIndexSet *v20; // x20
  NSMutableIndexSet *v21; // x20

  self->flags = self->flags & 0xFFFFE4DF | 0x20;
  -[DLWDNSBaseSocket setConnected:](self, "setConnected:", 0);
  -[DLWDobSocket setResolving:](self, "setResolving:", 0);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
    -[DLWBackend setDelegate:](v4, "setDelegate:", 0);
    objc_release(v4);
    -[DLWDobSocket setBackend:](self, "setBackend:", 0);
  }
  if ( (self->flags & 0x400) != 0 )
  {
    if ( !-[DLWDNSBaseSocket keepAlive](self, "keepAlive") || (flags = self->flags, (flags & 0x2080) == 0) )
    {
      -[DLWDohSocket setUpgraded:](self, "setUpgraded:", 5);
      flags = self->flags;
    }
    self->flags = flags & 0xFFFFFBFF;
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](self, "socket"));
  objc_release(v6);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](self, "socket"));
    -[DLWChainSocket setDelegate:](v7, "setDelegate:", 0);
    objc_release(v7);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](self, "socket"));
    -[DLWChainSocket teardown](v8, "teardown");
    objc_release(v8);
    -[DLWDobSocket setSocket:](self, "setSocket:", 0);
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket pendings](self, "pendings"));
  v10 = -[NSMutableArray count](v9, "count");
  objc_release(v9);
  if ( v10 )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket pendings](self, "pendings"));
    -[NSMutableArray removeAllObjects](v11, "removeAllObjects");
    objc_release(v11);
  }
  v12 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket pingTimer](self, "pingTimer"));
  -[DLWDispatchTimer stop](v12, "stop");
  objc_release(v12);
  -[DLWDohSocket setPingTimer:](self, "setPingTimer:", 0);
  session = self->session;
  if ( session )
  {
    nghttp2_session_del((__int64)session);
    self->session = 0;
  }
  v14 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket quic](self, "quic"));
  if ( v14 )
  {
    v15 = v14;
    v16 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket delegate](self, "delegate"));
    objc_release(v16);
    objc_release(v15);
    if ( !v16 )
    {
      v17 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket quic](self, "quic"));
      -[DLWDoqSocket close](v17, "close");
      objc_release(v17);
      -[DLWDohSocket setQuic:](self, "setQuic:", 0);
    }
  }
  head = self->head;
  if ( head )
  {
    do
    {
      var0 = head->var0;
      sub_1001A5F0C(head);
      head = var0;
    }
    while ( var0 );
    self->head = 0;
  }
  v20 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket querySet](self, "querySet"));
  -[NSMutableIndexSet removeAllIndexes](v20, "removeAllIndexes");
  objc_release(v20);
  v21 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket h3QuerySet](self, "h3QuerySet"));
  -[NSMutableIndexSet removeAllIndexes](v21, "removeAllIndexes");
  objc_release(v21);
  -[DLWDohSocket setH2Query:](self, "setH2Query:", 0);
  -[DLWDohSocket setH3Query:](self, "setH3Query:", 0);
}