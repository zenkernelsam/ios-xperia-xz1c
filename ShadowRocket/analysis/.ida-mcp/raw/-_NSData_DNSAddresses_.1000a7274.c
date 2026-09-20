// -[NSData DNSAddresses] @ 0x1000a7274
id __cdecl -[NSData DNSAddresses](NSData *self, SEL a2)
{
  return +[DLWDNSRecord parseDNSResponse:length:](
           &OBJC_CLASS___DLWDNSRecord,
           "parseDNSResponse:length:",
           -[NSData bytes](objc_retainAutorelease(self), "bytes"),
           -[NSData length](self, "length"));
}
