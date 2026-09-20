// -[GCDAsyncSocket synchronouslySetDelegate:delegateQueue:] @ 0x10020fe1c
void __cdecl -[GCDAsyncSocket synchronouslySetDelegate:delegateQueue:](GCDAsyncSocket *self, SEL a2, id a3, id a4)
{
  -[GCDAsyncSocket setDelegate:delegateQueue:synchronously:](
    self,
    "setDelegate:delegateQueue:synchronously:",
    a3,
    a4,
    1);
}
