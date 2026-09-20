// -[DLWDNSServer isDoQ] @ 0x100077ba8
bool __cdecl -[DLWDNSServer isDoQ](DLWDNSServer *self, SEL a2)
{
  return -[DLWDNSServer type](self, "type") == 4;
}
