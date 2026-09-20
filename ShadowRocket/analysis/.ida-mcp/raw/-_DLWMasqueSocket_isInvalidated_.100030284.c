// -[DLWMasqueSocket isInvalidated] @ 0x100030284
bool __cdecl -[DLWMasqueSocket isInvalidated](DLWMasqueSocket *self, SEL a2)
{
  return (id)-[DLWMasqueSocket sessionState](self, "sessionState") == (id)4;
}
