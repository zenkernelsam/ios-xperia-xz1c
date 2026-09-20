// -[DLWLwipSocket restartWriteTimeout] @ 0x1000114ac
void __cdecl -[DLWLwipSocket restartWriteTimeout](DLWLwipSocket *self, SEL a2)
{
  -[DLWLwipSocket endWriteTimeout](self, "endWriteTimeout");
  -[DLWLwipSocket startWriteTimeoutIfNeeded](self, "startWriteTimeoutIfNeeded");
}
