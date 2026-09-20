// -[DLWDNSQuery stop] @ 0x1000a4a04
void __cdecl -[DLWDNSQuery stop](DLWDNSQuery *self, SEL a2)
{
  DLWDNSQueryDelegate *v3; // x0
  DLWDNSQueryDelegate *v4; // x20

  -[DLWDNSQuery endQueryTimeout](self, "endQueryTimeout");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery delegate](self, "delegate"));
  v4 = v3;
  if ( v3 )
    -[DLWDNSQueryDelegate DNSQueryDidFinish:success:](v3, "DNSQueryDidFinish:success:", self, 1);
  objc_release(v4);
}
