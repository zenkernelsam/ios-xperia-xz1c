// -[DLWOpenConnectSocket isInvalidated] @ 0x10011f38c
bool __cdecl -[DLWOpenConnectSocket isInvalidated](DLWOpenConnectSocket *self, SEL a2)
{
  return -[DLWOpenConnectSocket sessionState](self, "sessionState") == 6;
}
