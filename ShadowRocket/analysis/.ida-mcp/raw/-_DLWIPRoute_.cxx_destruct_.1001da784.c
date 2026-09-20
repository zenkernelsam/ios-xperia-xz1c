// -[DLWIPRoute .cxx_destruct] @ 0x1001da784
void __cdecl -[DLWIPRoute .cxx_destruct](DLWIPRoute *self, SEL a2)
{
  objc_storeStrong((id *)&self->_IPv6Routes, 0);
  objc_storeStrong((id *)&self->_IPv4Routes, 0);
}
