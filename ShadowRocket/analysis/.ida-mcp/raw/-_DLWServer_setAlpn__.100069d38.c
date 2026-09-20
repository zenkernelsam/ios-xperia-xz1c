// -[DLWServer setAlpn:] @ 0x100069d38
void __cdecl -[DLWServer setAlpn:](DLWServer *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_alpn, a3);
}
