// -[DLWQuicSocket synchronouslySetDelegate:delegateQueue:] @ 0x10003edb8
void __cdecl -[DLWQuicSocket synchronouslySetDelegate:delegateQueue:](DLWQuicSocket *self, SEL a2, id a3, id a4)
{
  -[DLWQuicSocket setDelegate:delegateQueue:synchronously:](self, "setDelegate:delegateQueue:synchronously:", a3, a4, 1);
}
