// -[DLWDohSocket .cxx_destruct] @ 0x1001a9a5c size=0x90
void __cdecl -[DLWDohSocket .cxx_destruct](DLWDohSocket *self, SEL a2)
{
  objc_storeStrong((id *)&self->_pingTimer, 0);
  objc_storeStrong((id *)&self->_quic, 0);
  objc_storeStrong((id *)&self->_h3QuerySet, 0);
  objc_storeStrong((id *)&self->_querySet, 0);
  objc_storeStrong((id *)&self->_pendings, 0);
  objc_storeStrong((id *)&self->_packet, 0);
}