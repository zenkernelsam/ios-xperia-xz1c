// -[DLWMasqueSocket shouldStart] @ 0x1000302a0
bool __cdecl -[DLWMasqueSocket shouldStart](DLWMasqueSocket *self, SEL a2)
{
  return !-[DLWMasqueSocket sessionState](self, "sessionState")
      || (id)-[DLWMasqueSocket sessionState](self, "sessionState") == (id)3;
}
