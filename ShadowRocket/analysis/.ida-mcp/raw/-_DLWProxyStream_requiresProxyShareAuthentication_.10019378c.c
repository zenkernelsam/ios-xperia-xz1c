// -[DLWProxyStream requiresProxyShareAuthentication] @ 0x10019378c
bool __cdecl -[DLWProxyStream requiresProxyShareAuthentication](DLWProxyStream *self, SEL a2)
{
  return (-[DLWProxyStream features](self, "features") >> 8) & 1;
}
