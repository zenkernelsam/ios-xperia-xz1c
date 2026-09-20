// -[DLWLwipSocket synchronouslySetDelegateQueue:] @ 0x10000ed94
void __cdecl -[DLWLwipSocket synchronouslySetDelegateQueue:](DLWLwipSocket *self, SEL a2, id a3)
{
  -[DLWLwipSocket setDelegateQueue:synchronously:](self, "setDelegateQueue:synchronously:", a3, 1);
}
