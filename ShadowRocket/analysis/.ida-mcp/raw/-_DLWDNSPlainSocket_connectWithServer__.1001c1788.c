// -[DLWDNSPlainSocket connectWithServer:] @ 0x1001c1788 size=0x64
void __cdecl -[DLWDNSPlainSocket connectWithServer:](DLWDNSPlainSocket *self, SEL a2, id a3)
{
  DLWDNSServer *v4; // x20
  unsigned int v5; // w21

  -[DLWDNSBaseSocket setDnsServer:](self, "setDnsServer:", a3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v5 = -[DLWDNSServer hasNewProxy](v4, "hasNewProxy");
  objc_release(v4);
  if ( v5 )
    -[DLWDNSPlainSocket setupRelay](self, "setupRelay");
  else
    -[DLWDNSPlainSocket setupSocket](self, "setupSocket");
}