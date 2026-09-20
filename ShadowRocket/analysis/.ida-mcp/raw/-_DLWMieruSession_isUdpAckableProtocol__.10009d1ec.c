// -[DLWMieruSession isUdpAckableProtocol:] @ 0x10009d1ec size=0x14
bool __cdecl -[DLWMieruSession isUdpAckableProtocol:](DLWMieruSession *self, SEL a2, unsigned __int8 a3)
{
  return a3 == 4 || (a3 & 0xFFFFFFFB) == 2;
}