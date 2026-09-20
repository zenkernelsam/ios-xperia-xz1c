// -[GCDAsyncUdpSocket synchronouslySetDelegate:delegateQueue:] @ 0x100222c58
void __cdecl -[GCDAsyncUdpSocket synchronouslySetDelegate:delegateQueue:](
        GCDAsyncUdpSocket *self,
        SEL a2,
        id a3,
        id a4)
{
  -[GCDAsyncUdpSocket setDelegate:delegateQueue:synchronously:](
    self,
    "setDelegate:delegateQueue:synchronously:",
    a3,
    a4,
    1);
}
