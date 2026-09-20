// -[DLWDotSocket transportName] @ 0x10017770c size=0x58
id __cdecl -[DLWDotSocket transportName](DLWDotSocket *self, SEL a2)
{
  DLWDNSServer *v2; // x19
  __CFString *v3; // x20
  __CFString *v4; // x0

  v2 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  if ( -[DLWDNSServer isTCP](v2, "isTCP") )
    v3 = CFSTR("tcp");
  else
    v3 = CFSTR("tls");
  v4 = objc_retainAutoreleaseReturnValue(v3);
  objc_release(v2);
  return v3;
}