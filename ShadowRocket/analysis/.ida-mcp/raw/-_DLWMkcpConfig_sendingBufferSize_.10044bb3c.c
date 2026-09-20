// -[DLWMkcpConfig sendingBufferSize] @ 0x10044bb3c
unsigned int __cdecl -[DLWMkcpConfig sendingBufferSize](DLWMkcpConfig *self, SEL a2)
{
  unsigned int v3; // w20

  v3 = -[DLWMkcpConfig writeBuffer](self, "writeBuffer");
  return v3 / -[DLWMkcpConfig mtu](self, "mtu");
}
