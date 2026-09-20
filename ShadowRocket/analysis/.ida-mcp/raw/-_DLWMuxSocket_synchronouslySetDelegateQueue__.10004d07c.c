// -[DLWMuxSocket synchronouslySetDelegateQueue:] @ 0x10004d07c
void __cdecl -[DLWMuxSocket synchronouslySetDelegateQueue:](DLWMuxSocket *self, SEL a2, id a3)
{
  -[DLWMuxSocket setDelegateQueue:synchronously:](self, "setDelegateQueue:synchronously:", a3, 1);
}
