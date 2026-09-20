// -[DLWMuxSocket synchronouslySetDelegate:] @ 0x10004ceb8
void __cdecl -[DLWMuxSocket synchronouslySetDelegate:](DLWMuxSocket *self, SEL a2, id a3)
{
  -[DLWMuxSocket setDelegate:synchronously:](self, "setDelegate:synchronously:", a3, 1);
}
