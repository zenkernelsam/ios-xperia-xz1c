// -[DLWDohSocket dnsSocket:didConnectToServer:] @ 0x1001a9358 size=0xf4
void __cdecl -[DLWDohSocket dnsSocket:didConnectToServer:](DLWDohSocket *self, SEL a2, id a3, id a4)
{
  id v6; // x20
  DLWDoqSocket *v7; // x21
  DLWDoqSocket *v8; // x22
  DLWLogger *v9; // x21
  void *v10; // x22

  v6 = objc_retain(a4);
  v7 = (DLWDoqSocket *)objc_retain(a3);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket quic](self, "quic"));
  objc_release(v7);
  objc_release(v8);
  if ( v8 == v7 )
  {
    if ( byte_100804E10 == 1 )
    {
      v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "address"));
      -[DLWLogger log:format:](v9, "log:format:", 3, CFSTR("dns over https <%@> did upgrade to http/3"), v10);
      objc_release(v10);
      objc_release(v9);
    }
    self->flags |= 0x80u;
  }
  objc_release(v6);
}