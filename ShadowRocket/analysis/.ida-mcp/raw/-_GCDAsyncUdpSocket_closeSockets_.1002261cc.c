// -[GCDAsyncUdpSocket closeSockets] @ 0x1002261cc
void __cdecl -[GCDAsyncUdpSocket closeSockets](GCDAsyncUdpSocket *self, SEL a2)
{
  -[GCDAsyncUdpSocket closeSocket4](self, "closeSocket4");
  -[GCDAsyncUdpSocket closeSocket6](self, "closeSocket6");
  self->flags &= ~1u;
}
