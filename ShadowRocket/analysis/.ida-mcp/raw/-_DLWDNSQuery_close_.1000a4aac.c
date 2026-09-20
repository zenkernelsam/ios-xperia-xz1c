// -[DLWDNSQuery close] @ 0x1000a4aac
void __cdecl -[DLWDNSQuery close](DLWDNSQuery *self, SEL a2)
{
  -[DLWDNSQuery endQueryTimeout](self, "endQueryTimeout");
  -[DLWDNSQuery doQueryTimeout](self, "doQueryTimeout");
}
