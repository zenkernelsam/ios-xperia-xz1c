// -[DLWDNSServer isTCP] @ 0x100077bc4
bool __cdecl -[DLWDNSServer isTCP](DLWDNSServer *self, SEL a2)
{
  return -[DLWDNSServer type](self, "type") == 1;
}
