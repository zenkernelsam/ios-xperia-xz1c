// -[GCDAsyncUdpSocket synchronouslySetDelegateQueue:] @ 0x10022297c
void __cdecl -[GCDAsyncUdpSocket synchronouslySetDelegateQueue:](GCDAsyncUdpSocket *self, SEL a2, id a3)
{
  -[GCDAsyncUdpSocket setDelegateQueue:synchronously:](self, "setDelegateQueue:synchronously:", a3, 1);
}
