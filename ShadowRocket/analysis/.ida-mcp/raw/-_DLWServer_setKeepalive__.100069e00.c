// -[DLWServer setKeepalive:] @ 0x100069e00
void __cdecl -[DLWServer setKeepalive:](DLWServer *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_keepalive, a3);
}
