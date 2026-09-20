// -[DLWDNSQuery isActive] @ 0x1000a42c0
// attributes: thunk
bool __cdecl -[DLWDNSQuery isActive](DLWDNSQuery *self, SEL a2)
{
  return -[DLWDNSQuery timeoutActive](self, "timeoutActive");
}
