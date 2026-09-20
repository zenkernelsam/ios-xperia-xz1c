// -[DLWOpenConnectSocket isConnected] @ 0x10011f2e8
bool __cdecl -[DLWOpenConnectSocket isConnected](DLWOpenConnectSocket *self, SEL a2)
{
  return -[DLWOpenConnectSocket sessionState](self, "sessionState") == 5;
}
