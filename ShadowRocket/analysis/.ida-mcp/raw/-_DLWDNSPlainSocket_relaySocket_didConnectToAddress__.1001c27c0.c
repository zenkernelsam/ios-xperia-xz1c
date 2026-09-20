// -[DLWDNSPlainSocket relaySocket:didConnectToAddress:] @ 0x1001c27c0 size=0x70
void __cdecl -[DLWDNSPlainSocket relaySocket:didConnectToAddress:](DLWDNSPlainSocket *self, SEL a2, id a3, id a4)
{
  DLWDNSSocketDelegate *v5; // x20
  DLWDNSServer *v6; // x21

  -[DLWDNSPlainSocket setUpgrading:](self, "setUpgrading:", 0, a4);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket delegate](self, "delegate"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  -[DLWDNSSocketDelegate dnsSocket:didConnectToServer:](v5, "dnsSocket:didConnectToServer:", self, v6);
  objc_release(v6);
  objc_release(v5);
}