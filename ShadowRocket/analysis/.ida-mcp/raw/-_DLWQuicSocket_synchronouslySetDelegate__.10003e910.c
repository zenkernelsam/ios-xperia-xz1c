// -[DLWQuicSocket synchronouslySetDelegate:] @ 0x10003e910
void __cdecl -[DLWQuicSocket synchronouslySetDelegate:](DLWQuicSocket *self, SEL a2, id a3)
{
  -[DLWQuicSocket setDelegate:synchronously:](self, "setDelegate:synchronously:", a3, 1);
}
