// -[GCDAsyncSocket synchronouslySetDelegateQueue:] @ 0x10020f5d0
void __cdecl -[GCDAsyncSocket synchronouslySetDelegateQueue:](GCDAsyncSocket *self, SEL a2, id a3)
{
  -[GCDAsyncSocket setDelegateQueue:synchronously:](self, "setDelegateQueue:synchronously:", a3, 1);
}
