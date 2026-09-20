// -[DLWServer setIp:] @ 0x100069dc4
void __cdecl -[DLWServer setIp:](DLWServer *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_ip, a3);
}
