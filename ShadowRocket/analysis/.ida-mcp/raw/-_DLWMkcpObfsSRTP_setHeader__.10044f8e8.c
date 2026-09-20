// -[DLWMkcpObfsSRTP setHeader:] @ 0x10044f8e8
void __cdecl -[DLWMkcpObfsSRTP setHeader:](DLWMkcpObfsSRTP *self, SEL a2, unsigned __int16 a3)
{
  *(&self->super._size + 1) = a3;
}
