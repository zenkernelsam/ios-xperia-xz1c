// -[DLWDNSQuery fireTimeoutAtTime:] @ 0x1000a4304
void __cdecl -[DLWDNSQuery fireTimeoutAtTime:](DLWDNSQuery *self, SEL a2, double a3)
{
  DLWDNSResult *v5; // x20
  int v6; // w21
  DLWDNSQueryDelegate *v7; // x20

  if ( -[DLWDNSQuery shouldFireTimeoutAtTime:](self, "shouldFireTimeoutAtTime:") )
  {
    -[DLWDNSQuery setNumber:](self, "setNumber:", (unsigned int)-[DLWDNSQuery number](self, "number") + 1);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery dnsResult](self, "dnsResult"));
    if ( -[DLWDNSResult hasAny](v5, "hasAny") || -[DLWDNSQuery number](self, "number") > 3 )
    {
      objc_release(v5);
LABEL_5:
      -[DLWDNSQuery endQueryTimeout](self, "endQueryTimeout");
      -[DLWDNSQuery doQueryTimeout](self, "doQueryTimeout");
      return;
    }
    if ( -[DLWDNSQuery fallback](self, "fallback") )
    {
      v6 = -[DLWDNSQuery number](self, "number");
      objc_release(v5);
      if ( v6 > 1 )
        goto LABEL_5;
    }
    else
    {
      objc_release(v5);
    }
    -[DLWDNSQuery setNextRetryTime:](self, "setNextRetryTime:", a3 + 1.5);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery delegate](self, "delegate"));
    -[DLWDNSQueryDelegate DNSQueryDidQuery:number:](
      v7,
      "DNSQueryDidQuery:number:",
      self,
      -[DLWDNSQuery number](self, "number"));
    objc_release(v7);
  }
}
