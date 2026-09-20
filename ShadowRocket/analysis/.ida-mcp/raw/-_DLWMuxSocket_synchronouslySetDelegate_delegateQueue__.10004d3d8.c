// -[DLWMuxSocket synchronouslySetDelegate:delegateQueue:] @ 0x10004d3d8
void __cdecl -[DLWMuxSocket synchronouslySetDelegate:delegateQueue:](DLWMuxSocket *self, SEL a2, id a3, id a4)
{
  -[DLWMuxSocket setDelegate:delegateQueue:synchronously:](self, "setDelegate:delegateQueue:synchronously:", a3, a4, 1);
}
