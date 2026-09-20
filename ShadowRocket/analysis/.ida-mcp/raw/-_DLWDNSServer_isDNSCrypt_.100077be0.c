// -[DLWDNSServer isDNSCrypt] @ 0x100077be0
bool __cdecl -[DLWDNSServer isDNSCrypt](DLWDNSServer *self, SEL a2)
{
  return -[DLWDNSServer type](self, "type") == 5;
}
