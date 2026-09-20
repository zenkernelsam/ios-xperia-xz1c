// -[DLWDohSocket connect] @ 0x1001a8f60 size=0x84
void __cdecl -[DLWDohSocket connect](DLWDohSocket *self, SEL a2)
{
  DLWDNSServer *v3; // x20
  NSString *v4; // x21
  DLWDNSServer *v5; // x20
  void *v6; // x22

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer host](v3, "host"));
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v6 = (void *)-[DLWDNSServer port](v5, "port");
  objc_release(v5);
  -[DLWDobSocket lookupHost:port:](self, "lookupHost:port:", v4, v6);
  objc_release(v4);
}