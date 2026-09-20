// -[DLWMkcpObfsDTLS setLength:] @ 0x10044f784
void __cdecl -[DLWMkcpObfsDTLS setLength:](DLWMkcpObfsDTLS *self, SEL a2, unsigned __int16 a3)
{
  *(&self->super._size + 2) = a3;
}
