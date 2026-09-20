// -[DLWDohSocket dnsSocketDidClose:] @ 0x1001a9738 size=0x1bc
void __cdecl -[DLWDohSocket dnsSocketDidClose:](DLWDohSocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLogger *v5; // x21
  DLWDNSServer *v6; // x22
  NSString *v7; // x23
  NSMutableIndexSet *v8; // x22
  void *v9; // x21
  DLWDoqSocket *v10; // x22
  _QWORD v11[5]; // [xsp+8h] [xbp-58h] BYREF

  v4 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer address](v6, "address"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("dns over https <%@> did close http/3"), v7);
    objc_release(v7);
    objc_release(v6);
    objc_release(v5);
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket h3QuerySet](self, "h3QuerySet"));
  v9 = -[NSMutableIndexSet copy](v8, "copy");
  objc_release(v8);
  v11[0] = _NSConcreteStackBlock;
  v11[1] = 3254779904LL;
  v11[2] = sub_1001A98F4;
  v11[3] = &unk_1007187D0;
  v11[4] = self;
  objc_msgSend(v9, "enumerateIndexesUsingBlock:", v11);
  if ( !-[DLWDNSBaseSocket keepAlive](self, "keepAlive")
    || !(unsigned int)objc_msgSend(v4, "canUpgrade")
    || ((unsigned int)objc_msgSend(v4, "upgrade") & 1) == 0 )
  {
    self->flags = self->flags & 0xFFFFE6FF | 0x100;
    if ( -[DLWDohSocket h3Query](self, "h3Query") )
    {
      self->flags &= ~0x80u;
      v10 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket quic](self, "quic"));
      -[DLWDoqSocket close](v10, "close");
      objc_release(v10);
      -[DLWDohSocket setQuic:](self, "setQuic:", 0);
    }
    -[DLWDohSocket maybeCloseWithReason:](self, "maybeCloseWithReason:", CFSTR("failed to upgrade http/3"));
  }
  objc_release(v9);
  objc_release(v4);
}