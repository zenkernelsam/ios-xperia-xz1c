// -[DLWLwipSocket endLwipCallback] @ 0x100012f58
char __cdecl -[DLWLwipSocket endLwipCallback](DLWLwipSocket *self, SEL a2)
{
  _BOOL4 didAbortInLwipCallback; // w8
  unsigned __int64 lwipCallbackDepth; // x9
  unsigned __int64 v4; // x9

  didAbortInLwipCallback = self->didAbortInLwipCallback;
  lwipCallbackDepth = self->lwipCallbackDepth;
  if ( !lwipCallbackDepth || (v4 = lwipCallbackDepth - 1, (self->lwipCallbackDepth = v4) == 0) )
    self->didAbortInLwipCallback = 0;
  if ( didAbortInLwipCallback )
    return -13;
  else
    return 0;
}
