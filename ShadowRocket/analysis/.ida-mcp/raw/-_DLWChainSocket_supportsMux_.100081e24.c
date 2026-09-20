// -[DLWChainSocket supportsMux] @ 0x100081e24 size=0x1c
bool __cdecl -[DLWChainSocket supportsMux](DLWChainSocket *self, SEL a2)
{
  return -[DLWChainSocket type](self, "type") == 2;
}