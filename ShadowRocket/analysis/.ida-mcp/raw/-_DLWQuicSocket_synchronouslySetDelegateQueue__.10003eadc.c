// -[DLWQuicSocket synchronouslySetDelegateQueue:] @ 0x10003eadc
void __cdecl -[DLWQuicSocket synchronouslySetDelegateQueue:](DLWQuicSocket *self, SEL a2, id a3)
{
  -[DLWQuicSocket setDelegateQueue:synchronously:](self, "setDelegateQueue:synchronously:", a3, 1);
}
