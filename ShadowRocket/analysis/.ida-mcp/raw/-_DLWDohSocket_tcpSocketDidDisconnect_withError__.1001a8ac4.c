// -[DLWDohSocket tcpSocketDidDisconnect:withError:] @ 0x1001a8ac4 size=0x26c
void __cdecl -[DLWDohSocket tcpSocketDidDisconnect:withError:](DLWDohSocket *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  DLWLogger *v8; // x22
  DLWDNSServer *v9; // x23
  NSString *v10; // x0
  NSString *v11; // x24
  void *v12; // x25
  __CFString *v13; // x22
  double Current; // d8
  double v15; // d0
  double v16; // d8
  DLWBackend *v17; // x22
  DLWBackend *v18; // x22
  void *v19; // x22

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( byte_100804E10 == 1 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer address](v9, "address"));
    v11 = v10;
    if ( v7 )
    {
      v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "localizedDescription"));
      -[DLWLogger log:format:](v8, "log:format:", 3, CFSTR("dns over https <%@> did disconnect error => %@"), v11, v12);
      objc_release(v12);
    }
    else
    {
      -[DLWLogger log:format:](
        v8,
        "log:format:",
        3,
        CFSTR("dns over https <%@> did disconnect error => %@"),
        v10,
        CFSTR("none"));
    }
    objc_release(v11);
    objc_release(v9);
    objc_release(v8);
  }
  if ( v7 )
  {
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "domain"));
    if ( v13 == CFSTR("GCDAsyncSocketErrorDomain") && objc_msgSend(v7, "code") == (void *)7 )
    {
      Current = CFAbsoluteTimeGetCurrent();
      -[DLWDohSocket lastActive](self, "lastActive");
      v16 = Current - v15;
      objc_release(v13);
      if ( v16 < 3.0 )
        self->flags |= 0x400u;
    }
    else
    {
      objc_release(v13);
    }
  }
  v17 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
  objc_release(v17);
  if ( v17 )
  {
    v18 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
    -[DLWBackend setDelegate:](v18, "setDelegate:", 0);
    objc_release(v18);
    -[DLWDobSocket setBackend:](self, "setBackend:", 0);
  }
  -[DLWDNSBaseSocket setPending:](self, "setPending:", 0);
  -[DLWDobSocket setResolving:](self, "setResolving:", 0);
  self->flags = self->flags & 0xFFFFF5FF | 0x200;
  if ( v7 )
  {
    v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "localizedDescription"));
    -[DLWDohSocket maybeCloseWithReason:](self, "maybeCloseWithReason:", v19);
    objc_release(v19);
  }
  else
  {
    -[DLWDohSocket maybeCloseWithReason:](self, "maybeCloseWithReason:", CFSTR("none"));
  }
  objc_release(v7);
  objc_release(v6);
}