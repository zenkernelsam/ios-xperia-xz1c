// -[DLWTailscaleSocket closeUDP4Socket] @ 0x10012f6ec
void __cdecl -[DLWTailscaleSocket closeUDP4Socket](DLWTailscaleSocket *self, SEL a2)
{
  sub_10012F718(&self->_udp4ReadSource, &self->_udp4Sock, &self->_udp4SocketGeneration);
}
