// -[DLWDNSBaseSocket isConnecting] @ 0x1001bfe24 size=0x4
// attributes: thunk
bool __cdecl -[DLWDNSBaseSocket isConnecting](DLWDNSBaseSocket *self, SEL a2)
{
  return -[DLWDNSBaseSocket pending](self, "pending");
}