// -[DLWDNSBaseSocket server] @ 0x1001bfde0 size=0x44
id __cdecl -[DLWDNSBaseSocket server](DLWDNSBaseSocket *self, SEL a2)
{
  DLWDNSServer *v2; // x19
  NSString *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer address](v2, "address"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}