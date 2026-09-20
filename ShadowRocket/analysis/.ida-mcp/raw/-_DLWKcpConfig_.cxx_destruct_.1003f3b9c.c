// -[DLWKcpConfig .cxx_destruct] @ 0x1003f3b9c
void __cdecl -[DLWKcpConfig .cxx_destruct](DLWKcpConfig *self, SEL a2)
{
  objc_storeStrong((id *)&self->_mode, 0);
  objc_storeStrong((id *)&self->_crypt, 0);
  objc_storeStrong((id *)&self->_key, 0);
}
