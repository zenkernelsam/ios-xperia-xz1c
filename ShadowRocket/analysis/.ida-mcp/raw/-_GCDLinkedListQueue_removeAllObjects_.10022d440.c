// -[GCDLinkedListQueue removeAllObjects] @ 0x10022d440
void __cdecl -[GCDLinkedListQueue removeAllObjects](GCDLinkedListQueue *self, SEL a2)
{
  GCDLinkedListNode *v3; // x0
  GCDLinkedListNode *v4; // x20
  GCDLinkedListNode *v5; // x21
  GCDLinkedListNode *head; // x0
  GCDLinkedListNode *tail; // x0

  v3 = objc_retain(self->_head);
  if ( v3 )
  {
    v4 = v3;
    do
    {
      v5 = objc_retainAutoreleasedReturnValue(-[GCDLinkedListNode next](v4, "next"));
      -[GCDLinkedListNode setNext:](v4, "setNext:", 0);
      -[GCDLinkedListNode setValue:](v4, "setValue:", 0);
      objc_release(v4);
      v4 = v5;
    }
    while ( v5 );
  }
  self->_count = 0;
  head = self->_head;
  self->_head = 0;
  objc_release(head);
  tail = self->_tail;
  self->_tail = 0;
  objc_release(tail);
  ++self->_mutations;
}
