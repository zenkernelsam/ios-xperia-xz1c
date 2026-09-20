// -[DLWMkcpCrypt overhead] @ 0x10044eb64
unsigned int __cdecl -[DLWMkcpCrypt overhead](DLWMkcpCrypt *self, SEL a2)
{
  if ( self->enc )
    return 16;
  else
    return 6;
}
