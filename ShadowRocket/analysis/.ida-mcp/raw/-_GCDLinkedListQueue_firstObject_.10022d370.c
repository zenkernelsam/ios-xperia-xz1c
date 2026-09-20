// -[GCDLinkedListQueue firstObject] @ 0x10022d370
id __cdecl -[GCDLinkedListQueue firstObject](GCDLinkedListQueue *self, SEL a2)
{
  GCDLinkedListNode *head; // x0

  head = self->_head;
  if ( head )
    head = (GCDLinkedListNode *)objc_retainAutoreleasedReturnValue(-[GCDLinkedListNode value](head, "value"));
  return objc_autoreleaseReturnValue(head);
}
