// -[GCDAsyncUdpSocket synchronouslySetDelegate:] @ 0x1002227b0
void __cdecl -[GCDAsyncUdpSocket synchronouslySetDelegate:](GCDAsyncUdpSocket *self, SEL a2, id a3)
{
  -[GCDAsyncUdpSocket setDelegate:synchronously:](self, "setDelegate:synchronously:", a3, 1);
}
