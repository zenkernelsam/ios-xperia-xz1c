// -[DLWIcmpTunnel .cxx_destruct] @ 0x100048160 size=0x48
void __cdecl -[DLWIcmpTunnel .cxx_destruct](DLWIcmpTunnel *self, SEL a2)
{
  objc_storeStrong((id *)&self->_headers, 0);
  objc_storeStrong((id *)&self->_queue, 0);
  objc_storeStrong((id *)&self->_source6, 0);
  objc_storeStrong((id *)&self->_source, 0);
}