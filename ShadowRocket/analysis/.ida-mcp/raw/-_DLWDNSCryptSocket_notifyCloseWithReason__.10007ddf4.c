// -[DLWDNSCryptSocket notifyCloseWithReason:] @ 0x10007ddf4 size=0x10c
void __cdecl -[DLWDNSCryptSocket notifyCloseWithReason:](DLWDNSCryptSocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLogger *v5; // x21
  id v6; // x22
  DLWDNSSocketDelegate *v7; // x0
  DLWDNSSocketDelegate *v8; // x21

  v4 = objc_retain(a3);
  if ( !-[DLWDNSCryptSocket closed](self, "closed") && !-[DLWDNSBaseSocket failed](self, "failed") )
  {
    if ( byte_100804E10 == 1 )
    {
      v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket server](self, "server"));
      -[DLWLogger log:format:](v5, "log:format:", 1, CFSTR("dnscrypt <%@> close => %@"), v6, v4);
      objc_release(v6);
      objc_release(v5);
    }
    -[DLWDNSBaseSocket setFailed:](self, "setFailed:", 1);
    -[DLWDNSBaseSocket setPending:](self, "setPending:", 0);
    -[DLWDNSBaseSocket setConnected:](self, "setConnected:", 0);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket delegate](self, "delegate"));
    v8 = v7;
    if ( v7 )
      -[DLWDNSSocketDelegate dnsSocketDidClose:](v7, "dnsSocketDidClose:", self);
    objc_release(v8);
  }
  objc_release(v4);
}