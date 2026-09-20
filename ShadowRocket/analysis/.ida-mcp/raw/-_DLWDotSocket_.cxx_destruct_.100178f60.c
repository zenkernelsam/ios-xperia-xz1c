// -[DLWDotSocket .cxx_destruct] @ 0x100178f60 size=0x40
void __cdecl -[DLWDotSocket .cxx_destruct](DLWDotSocket *self, SEL a2)
{
  objc_storeStrong((id *)&self->_packet, 0);
  objc_storeStrong((id *)&self->_packets, 0);
}