// -[DLWDNSQuery startWithQueue:] @ 0x1000a41d0
void __cdecl -[DLWDNSQuery startWithQueue:](DLWDNSQuery *self, SEL a2, id a3)
{
  double v4; // d8
  DLWDNSQueryDelegate *v5; // x20
  DLWDNSQueryDelegate *v6; // x20

  if ( !-[DLWDNSQuery timeoutActive](self, "timeoutActive", a3) )
  {
    -[DLWDNSQuery setTimeoutActive:](self, "setTimeoutActive:", 1);
    if ( -[DLWDNSQuery mdns](self, "mdns") )
      v4 = 1.5;
    else
      v4 = 2.0;
    -[DLWDNSQuery setNextRetryTime:](self, "setNextRetryTime:", CFAbsoluteTimeGetCurrent() + v4);
  }
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery delegate](self, "delegate"));
  objc_release(v5);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery delegate](self, "delegate"));
    -[DLWDNSQueryDelegate DNSQueryDidStart:](v6, "DNSQueryDidStart:", self);
    objc_release(v6);
  }
}
