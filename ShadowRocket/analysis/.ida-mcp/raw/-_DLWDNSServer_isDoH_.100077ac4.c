// -[DLWDNSServer isDoH] @ 0x100077ac4
bool __cdecl -[DLWDNSServer isDoH](DLWDNSServer *self, SEL a2)
{
  return -[DLWDNSServer type](self, "type") == 3;
}
