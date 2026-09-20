// -[DLWDotSocket isPreTLSBackendRequired] @ 0x100178a08 size=0x3c
bool __cdecl -[DLWDotSocket isPreTLSBackendRequired](DLWDotSocket *self, SEL a2)
{
  DLWDNSServer *v2; // x19
  unsigned __int8 v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v3 = -[DLWDNSServer isTCP](v2, "isTCP");
  objc_release(v2);
  return v3 ^ 1;
}