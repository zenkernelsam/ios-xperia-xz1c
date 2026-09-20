// -[DLWMasqueSocket isConnected] @ 0x10003022c
bool __cdecl -[DLWMasqueSocket isConnected](DLWMasqueSocket *self, SEL a2)
{
  return (id)-[DLWMasqueSocket sessionState](self, "sessionState") == (id)2;
}
