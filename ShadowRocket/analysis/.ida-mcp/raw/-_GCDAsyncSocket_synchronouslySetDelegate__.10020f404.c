// -[GCDAsyncSocket synchronouslySetDelegate:] @ 0x10020f404
void __cdecl -[GCDAsyncSocket synchronouslySetDelegate:](GCDAsyncSocket *self, SEL a2, id a3)
{
  -[GCDAsyncSocket setDelegate:synchronously:](self, "setDelegate:synchronously:", a3, 1);
}
