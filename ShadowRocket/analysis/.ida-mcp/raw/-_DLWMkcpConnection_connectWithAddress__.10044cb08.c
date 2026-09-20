// -[DLWMkcpConnection connectWithAddress:] @ 0x10044cb08
bool __cdecl -[DLWMkcpConnection connectWithAddress:](DLWMkcpConnection *self, SEL a2, id a3)
{
  return -[DLWMkcpConnection connectWithAddress:withTimeout:](self, "connectWithAddress:withTimeout:", a3, -1.0);
}
