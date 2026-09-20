// -[DLWMDNSSocket connectWithServer:] @ 0x1001c029c
void __cdecl -[DLWMDNSSocket connectWithServer:](DLWMDNSSocket *self, SEL a2, id a3)
{
  DLWDNSSocketDelegate *v4; // x20
  DLWDNSServer *v5; // x21

  -[DLWDNSBaseSocket setDnsServer:](self, "setDnsServer:", a3);
  -[DLWDNSBaseSocket setConnected:](self, "setConnected:", 1);
  -[DLWDNSBaseSocket setFailed:](self, "setFailed:", 0);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket delegate](self, "delegate"));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  -[DLWDNSSocketDelegate dnsSocket:didConnectToServer:](v4, "dnsSocket:didConnectToServer:", self, v5);
  objc_release(v5);
  objc_release(v4);
}
