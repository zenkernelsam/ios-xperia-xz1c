// -[DLWMkcpObfsSRTP setNumber:] @ 0x10044f908
void __cdecl -[DLWMkcpObfsSRTP setNumber:](DLWMkcpObfsSRTP *self, SEL a2, unsigned __int16 a3)
{
  *(&self->super._size + 2) = a3;
}
