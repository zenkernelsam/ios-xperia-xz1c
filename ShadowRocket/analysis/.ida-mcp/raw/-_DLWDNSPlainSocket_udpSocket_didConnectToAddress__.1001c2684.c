// -[DLWDNSPlainSocket udpSocket:didConnectToAddress:] @ 0x1001c2684 size=0x64
void __cdecl -[DLWDNSPlainSocket udpSocket:didConnectToAddress:](DLWDNSPlainSocket *self, SEL a2, id a3, id a4)
{
  DLWDNSSocketDelegate *v5; // x20
  DLWDNSServer *v6; // x21

  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket delegate](self, "delegate", a3, a4));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  -[DLWDNSSocketDelegate dnsSocket:didConnectToServer:](v5, "dnsSocket:didConnectToServer:", self, v6);
  objc_release(v6);
  objc_release(v5);
}