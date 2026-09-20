// -[DLWDohSocket socketDidHandshake:] @ 0x1001a7fcc size=0x1c8
void __cdecl -[DLWDohSocket socketDidHandshake:](DLWDohSocket *self, SEL a2, id a3)
{
  id v4; // x19
  int flags; // w8
  DLWBackend *v6; // x21
  DLWBackend *v7; // x23
  id v8; // x22
  int v9; // w9
  DLWDNSSocketDelegate *v10; // x0
  DLWDNSSocketDelegate *v11; // x21
  OS_dispatch_queue *v12; // x22
  _QWORD v13[4]; // [xsp+0h] [xbp-60h] BYREF
  id v14; // [xsp+20h] [xbp-40h]
  DLWDohSocket *v15; // [xsp+28h] [xbp-38h]

  v4 = objc_retain(a3);
  flags = self->flags;
  if ( (flags & 2) != 0 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
    if ( v6 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
      v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend ALPN](v7, "ALPN"));
      objc_release(v7);
    }
    else
    {
      v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "ALPN"));
    }
    objc_release(v6);
    if ( (unsigned int)objc_msgSend(v8, "isEqualToString:", CFSTR("h2")) )
      v9 = -2;
    else
      v9 = -5;
    self->flags &= v9;
    objc_release(v8);
  }
  else
  {
    self->flags = flags & 0xFFFFFFF9;
  }
  -[DLWDohSocket setUpgraded:](self, "setUpgraded:", 0);
  self->flags &= ~0x20u;
  -[DLWDNSBaseSocket setConnected:](self, "setConnected:", 1);
  -[DLWDohSocket tcpSocketDidSecure:](self, "tcpSocketDidSecure:", v4);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket delegate](self, "delegate"));
  v11 = v10;
  if ( v10 && (objc_opt_respondsToSelector(v10, "dnsSocket:didConnectToServer:") & 1) != 0 )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
    v13[0] = _NSConcreteStackBlock;
    v13[1] = 3254779904LL;
    v13[2] = sub_1001A8194;
    v13[3] = &unk_1007186A0;
    v14 = objc_retain(v11);
    v15 = self;
    dispatch_async((dispatch_queue_t)v12, v13);
    objc_release(v12);
    objc_release(v14);
  }
  objc_release(v11);
  objc_release(v4);
}