// -[DLWLwipSocket restartReadTimeout] @ 0x100011270
void __cdecl -[DLWLwipSocket restartReadTimeout](DLWLwipSocket *self, SEL a2)
{
  -[DLWLwipSocket endReadTimeout](self, "endReadTimeout");
  -[DLWLwipSocket startReadTimeoutIfNeeded](self, "startReadTimeoutIfNeeded");
}
