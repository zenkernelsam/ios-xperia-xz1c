// -[DLWMessageContext nextQueuedMessageSequence] @ 0x10015519c
unsigned __int64 __cdecl -[DLWMessageContext nextQueuedMessageSequence](DLWMessageContext *self, SEL a2)
{
  unsigned __int64 *p_queuedMessageSequence; // x8
  unsigned __int64 v3; // x9
  unsigned __int64 result; // x0

  p_queuedMessageSequence = &self->_queuedMessageSequence;
  do
  {
    v3 = __ldxr(p_queuedMessageSequence);
    result = v3 + 1;
  }
  while ( __stxr(v3 + 1, p_queuedMessageSequence) );
  return result;
}
