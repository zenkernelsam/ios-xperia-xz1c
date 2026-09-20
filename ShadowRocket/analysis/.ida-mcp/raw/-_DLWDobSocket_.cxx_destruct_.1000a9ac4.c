// -[DLWDobSocket .cxx_destruct] @ 0x1000a9ac4 size=0x40
void __cdecl -[DLWDobSocket .cxx_destruct](DLWDobSocket *self, SEL a2)
{
  objc_storeStrong((id *)&self->_socket, 0);
  objc_storeStrong((id *)&self->_backend, 0);
}