// -[DLWDNSPlainSocket relaySocket:didReceiveData:] @ 0x1001c2830 size=0xc0
void __cdecl -[DLWDNSPlainSocket relaySocket:didReceiveData:](DLWDNSPlainSocket *self, SEL a2, id a3, id a4)
{
  id v5; // x20
  DLWDNSSocketDelegate *v6; // x21
  DLWDNSServer *v7; // x22
  NSString *v8; // x23

  v5 = objc_retain(a4);
  -[DLWDNSPlainSocket setUpgrading:](self, "setUpgrading:", 0);
  -[DLWDNSBaseSocket setRxPackets:](
    self,
    "setRxPackets:",
    (char *)-[DLWDNSPlainSocket rxPackets](self, "rxPackets") + 1);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket delegate](self, "delegate"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer address](v7, "address"));
  -[DLWDNSSocketDelegate dnsSocket:didReceiveData:fromServer:](v6, "dnsSocket:didReceiveData:fromServer:", self, v5, v8);
  objc_release(v5);
  objc_release(v8);
  objc_release(v7);
  objc_release(v6);
}