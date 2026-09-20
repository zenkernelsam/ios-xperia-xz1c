// -[DLWQuicSocket closeUnusedSocket:] @ 0x1000405f0
void __cdecl -[DLWQuicSocket closeUnusedSocket:](DLWQuicSocket *self, SEL a2, int a3)
{
  if ( *(_QWORD *)&self->socket4FD != __PAIR64__(a3, a3) )
    -[DLWQuicSocket closeSocket:](self, "closeSocket:");
}
