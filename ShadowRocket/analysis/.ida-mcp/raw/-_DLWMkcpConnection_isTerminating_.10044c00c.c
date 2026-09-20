// -[DLWMkcpConnection isTerminating] @ 0x10044c00c
bool __cdecl -[DLWMkcpConnection isTerminating](DLWMkcpConnection *self, SEL a2)
{
  return -[DLWMkcpConnection state](self, "state") == 3
      || -[DLWMkcpConnection state](self, "state") == 5
      || -[DLWMkcpConnection state](self, "state") == 6;
}
