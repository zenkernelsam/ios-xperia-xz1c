// -[DLWDNSBaseSocket socketId] @ 0x1001bfd9c size=0x44
id __cdecl -[DLWDNSBaseSocket socketId](DLWDNSBaseSocket *self, SEL a2)
{
  DLWDNSServer *v2; // x19
  id v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer uuid](v2, "uuid"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}