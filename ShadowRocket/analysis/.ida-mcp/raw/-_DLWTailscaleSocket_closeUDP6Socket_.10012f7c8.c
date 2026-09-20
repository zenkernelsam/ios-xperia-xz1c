// -[DLWTailscaleSocket closeUDP6Socket] @ 0x10012f7c8
void __cdecl -[DLWTailscaleSocket closeUDP6Socket](DLWTailscaleSocket *self, SEL a2)
{
  sub_10012F718(&self->_udp6ReadSource, &self->_udp6Sock, &self->_udp6SocketGeneration);
}
