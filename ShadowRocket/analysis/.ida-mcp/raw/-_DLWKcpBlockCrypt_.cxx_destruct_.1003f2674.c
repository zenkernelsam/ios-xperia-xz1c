// -[DLWKcpBlockCrypt .cxx_destruct] @ 0x1003f2674
void __cdecl -[DLWKcpBlockCrypt .cxx_destruct](DLWKcpBlockCrypt *self, SEL a2)
{
  objc_storeStrong((id *)&self->_encryptBuffer, 0);
  objc_storeStrong((id *)&self->_decryptBuffer, 0);
  objc_storeStrong((id *)&self->_derivedKey, 0);
}
