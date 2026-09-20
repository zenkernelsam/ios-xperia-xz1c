// -[DLWTcpStream setPcb:] @ 0x100185c00
void __cdecl -[DLWTcpStream setPcb:](DLWTcpStream *self, SEL a2, tcp_pcb *a3)
{
  self->_pcb = a3;
}
