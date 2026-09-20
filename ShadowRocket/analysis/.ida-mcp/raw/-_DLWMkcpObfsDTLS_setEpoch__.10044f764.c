// -[DLWMkcpObfsDTLS setEpoch:] @ 0x10044f764
void __cdecl -[DLWMkcpObfsDTLS setEpoch:](DLWMkcpObfsDTLS *self, SEL a2, unsigned __int16 a3)
{
  *(&self->super._size + 1) = a3;
}
