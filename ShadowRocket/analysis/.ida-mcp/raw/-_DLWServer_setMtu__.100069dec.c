// -[DLWServer setMtu:] @ 0x100069dec
void __cdecl -[DLWServer setMtu:](DLWServer *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_mtu, a3);
}
