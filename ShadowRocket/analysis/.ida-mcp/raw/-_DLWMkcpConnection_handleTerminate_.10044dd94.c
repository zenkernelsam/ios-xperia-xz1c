// -[DLWMkcpConnection handleTerminate] @ 0x10044dd94
void __cdecl -[DLWMkcpConnection handleTerminate](DLWMkcpConnection *self, SEL a2)
{
  unsigned int v3; // w0

  v3 = -[DLWMkcpConnection state](self, "state");
  if ( v3 <= 3 )
    -[DLWMkcpConnection setState:](self, "setState:", (0x5040304u >> (8 * (v3 & 0x1F))) & 7);
}
