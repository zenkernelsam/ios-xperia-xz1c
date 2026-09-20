// -[DLWMkcpConnection elapsed] @ 0x10044c05c
unsigned int __cdecl -[DLWMkcpConnection elapsed](DLWMkcpConnection *self, SEL a2)
{
  int v3; // w20
  timeval v5; // [xsp+0h] [xbp-20h] BYREF

  gettimeofday(&v5, 0);
  v3 = v5.tv_usec / 1000 + 1000 * LODWORD(v5.tv_sec);
  return v3 - (unsigned int)-[DLWMkcpConnection since](self, "since");
}
