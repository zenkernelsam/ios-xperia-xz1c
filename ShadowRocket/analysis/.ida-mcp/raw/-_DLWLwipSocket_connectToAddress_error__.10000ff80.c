// -[DLWLwipSocket connectToAddress:error:] @ 0x10000ff80 size=0x8
bool __cdecl -[DLWLwipSocket connectToAddress:error:](DLWLwipSocket *self, SEL a2, id a3, id *a4)
{
  return -[DLWLwipSocket connectToAddress:withTimeout:error:](self, "connectToAddress:withTimeout:error:", a3, a4, -1.0);
}