// -[DLWDotSocket closeWithReason:] @ 0x100177d20 size=0x2b8
void __cdecl -[DLWDotSocket closeWithReason:](DLWDotSocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLogger *v5; // x21
  id v6; // x22
  id v7; // x23
  DLWBackend *v8; // x21
  DLWBackend *v9; // x21
  DLWChainSocket *v10; // x21
  DLWChainSocket *v11; // x21
  DLWChainSocket *v12; // x21
  DLWDNSSocketDelegate *v13; // x21
  DLWDNSSocketDelegate *v14; // x21
  DLWDotSocket *v15; // x0
  DLWDotSocket *v16; // x22
  OS_dispatch_queue *v17; // x20
  _QWORD block[4]; // [xsp+20h] [xbp-60h] BYREF
  id v19; // [xsp+40h] [xbp-40h]
  id v20; // [xsp+48h] [xbp-38h]

  v4 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDotSocket transportName](self, "transportName"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket server](self, "server"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("dns over %@ <%@> close reason => %@"), v6, v7, v4);
    objc_release(v7);
    objc_release(v6);
    objc_release(v5);
  }
  self->flags |= 2u;
  -[DLWDobSocket setResolving:](self, "setResolving:", 0);
  -[DLWDNSBaseSocket setConnected:](self, "setConnected:", 0);
  -[DLWDNSBaseSocket setPending:](self, "setPending:", 0);
  -[DLWDNSBaseSocket setRxPackets:](self, "setRxPackets:", 0);
  -[DLWDNSBaseSocket setTxPackets:](self, "setTxPackets:", 0);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
  objc_release(v8);
  if ( v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
    -[DLWBackend setDelegate:](v9, "setDelegate:", 0);
    objc_release(v9);
    -[DLWDobSocket setBackend:](self, "setBackend:", 0);
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](self, "socket"));
  objc_release(v10);
  if ( v10 )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](self, "socket"));
    -[DLWChainSocket setDelegate:](v11, "setDelegate:", 0);
    objc_release(v11);
    v12 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](self, "socket"));
    -[DLWChainSocket teardown](v12, "teardown");
    objc_release(v12);
    -[DLWDobSocket setSocket:](self, "setSocket:", 0);
  }
  v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket delegate](self, "delegate"));
  objc_release(v13);
  if ( v13 )
  {
    v14 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket delegate](self, "delegate"));
    if ( (self->flags & 1) != 0 )
      v15 = 0;
    else
      v15 = self;
    v16 = objc_retain(v15);
    if ( v14 )
    {
      v17 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_100177FD8;
      block[3] = &unk_1007186A0;
      v19 = objc_retain(v14);
      v20 = objc_retain(v16);
      dispatch_async((dispatch_queue_t)v17, block);
      objc_release(v17);
      objc_release(v20);
      objc_release(v19);
    }
    objc_release(v16);
    objc_release(v14);
  }
  else
  {
    -[DLWDobSocket detachWeakReferences](self, "detachWeakReferences");
  }
  objc_release(v4);
}