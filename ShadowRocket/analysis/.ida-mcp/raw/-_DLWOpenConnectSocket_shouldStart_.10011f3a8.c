// -[DLWOpenConnectSocket shouldStart] @ 0x10011f3a8
bool __cdecl -[DLWOpenConnectSocket shouldStart](DLWOpenConnectSocket *self, SEL a2)
{
  return -[DLWOpenConnectSocket sessionState](self, "sessionState") == 0;
}
