// -[DLWMessageContext .cxx_destruct] @ 0x1001551d4
void __cdecl -[DLWMessageContext .cxx_destruct](DLWMessageContext *self, SEL a2)
{
  objc_storeStrong((id *)&self->_pingChannel, 0);
  objc_storeStrong((id *)&self->_tunnelChannel, 0);
}
