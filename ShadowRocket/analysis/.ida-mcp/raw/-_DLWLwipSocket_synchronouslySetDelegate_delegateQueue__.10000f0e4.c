// -[DLWLwipSocket synchronouslySetDelegate:delegateQueue:] @ 0x10000f0e4
void __cdecl -[DLWLwipSocket synchronouslySetDelegate:delegateQueue:](DLWLwipSocket *self, SEL a2, id a3, id a4)
{
  -[DLWLwipSocket setDelegate:delegateQueue:synchronously:](self, "setDelegate:delegateQueue:synchronously:", a3, a4, 1);
}
