// -[DLWLwipSocket beginLwipCallback] @ 0x100012f40 size=0x18
void __cdecl -[DLWLwipSocket beginLwipCallback](DLWLwipSocket *self, SEL a2)
{
  unsigned __int64 lwipCallbackDepth; // x8

  lwipCallbackDepth = self->lwipCallbackDepth;
  if ( !lwipCallbackDepth )
    self->didAbortInLwipCallback = 0;
  self->lwipCallbackDepth = lwipCallbackDepth + 1;
}