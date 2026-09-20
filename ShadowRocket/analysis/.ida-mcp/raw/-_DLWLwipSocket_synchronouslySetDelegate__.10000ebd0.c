// -[DLWLwipSocket synchronouslySetDelegate:] @ 0x10000ebd0
void __cdecl -[DLWLwipSocket synchronouslySetDelegate:](DLWLwipSocket *self, SEL a2, id a3)
{
  -[DLWLwipSocket setDelegate:synchronously:](self, "setDelegate:synchronously:", a3, 1);
}
