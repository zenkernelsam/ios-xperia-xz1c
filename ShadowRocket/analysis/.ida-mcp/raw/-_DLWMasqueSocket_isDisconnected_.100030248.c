// -[DLWMasqueSocket isDisconnected] @ 0x100030248
bool __cdecl -[DLWMasqueSocket isDisconnected](DLWMasqueSocket *self, SEL a2)
{
  return !-[DLWMasqueSocket sessionState](self, "sessionState")
      || (id)-[DLWMasqueSocket sessionState](self, "sessionState") == (id)3;
}
