// -[DLWServer setDns:] @ 0x100069dd8
void __cdecl -[DLWServer setDns:](DLWServer *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_dns, a3);
}
