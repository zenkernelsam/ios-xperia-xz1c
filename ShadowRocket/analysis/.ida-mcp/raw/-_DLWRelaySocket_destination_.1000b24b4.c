// -[DLWRelaySocket destination] @ 0x1000b24b4
// attributes: thunk
id __cdecl -[DLWRelaySocket destination](DLWRelaySocket *self, SEL a2)
{
  return -[DLWRelaySocket socketId](self, "socketId");
}
