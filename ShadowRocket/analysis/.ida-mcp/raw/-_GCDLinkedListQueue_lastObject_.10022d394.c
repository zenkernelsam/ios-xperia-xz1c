// -[GCDLinkedListQueue lastObject] @ 0x10022d394
id __cdecl -[GCDLinkedListQueue lastObject](GCDLinkedListQueue *self, SEL a2)
{
  GCDLinkedListNode *tail; // x0

  tail = self->_tail;
  if ( tail )
    tail = (GCDLinkedListNode *)objc_retainAutoreleasedReturnValue(-[GCDLinkedListNode value](tail, "value"));
  return objc_autoreleaseReturnValue(tail);
}
