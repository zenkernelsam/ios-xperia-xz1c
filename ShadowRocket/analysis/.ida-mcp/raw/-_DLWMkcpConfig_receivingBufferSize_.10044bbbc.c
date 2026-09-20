// -[DLWMkcpConfig receivingBufferSize] @ 0x10044bbbc
unsigned int __cdecl -[DLWMkcpConfig receivingBufferSize](DLWMkcpConfig *self, SEL a2)
{
  unsigned int v3; // w20

  v3 = -[DLWMkcpConfig readBuffer](self, "readBuffer");
  return v3 / -[DLWMkcpConfig mtu](self, "mtu");
}
