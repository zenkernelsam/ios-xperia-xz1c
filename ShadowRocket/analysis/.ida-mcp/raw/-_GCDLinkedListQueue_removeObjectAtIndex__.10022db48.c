// -[GCDLinkedListQueue removeObjectAtIndex:] @ 0x10022db48
void __cdecl -[GCDLinkedListQueue removeObjectAtIndex:](GCDLinkedListQueue *self, SEL a2, unsigned __int64 a3)
{
  GCDLinkedListNode *v5; // x0
  GCDLinkedListNode *v6; // x20
  bool v7; // zf
  GCDLinkedListNode *v8; // x0
  GCDLinkedListNode *head; // x8
  GCDLinkedListNode *v10; // x21
  unsigned __int64 v11; // x24
  GCDLinkedListNode *v12; // x23
  GCDLinkedListNode *v14; // x22
  GCDLinkedListNode *v15; // x22
  GCDLinkedListNode *tail; // x0

  if ( self->_count <= a3 )
    objc_exception_throw(
      objc_autorelease(
        objc_retainAutoreleasedReturnValue(
          +[NSException exceptionWithName:reason:userInfo:](
            &OBJC_CLASS___NSException,
            "exceptionWithName:reason:userInfo:",
            NSRangeException,
            CFSTR("Index out of bounds"),
            0))));
  v5 = objc_retain(self->_head);
  v6 = v5;
  if ( v5 )
    v7 = a3 == 0;
  else
    v7 = 1;
  if ( v7 )
  {
    ++self->_mutations;
    v8 = objc_retainAutoreleasedReturnValue(-[GCDLinkedListNode next](v5, "next"));
    head = self->_head;
    self->_head = v8;
    objc_release(head);
    if ( !self->_head )
    {
      v10 = 0;
      tail = self->_tail;
      self->_tail = 0;
      goto LABEL_15;
    }
    v10 = 0;
  }
  else
  {
    v10 = 0;
    v11 = 1;
    do
    {
      v12 = v10;
      v10 = objc_retain(v6);
      objc_release(v12);
      v6 = objc_retainAutoreleasedReturnValue(-[GCDLinkedListNode next](v10, "next"));
      objc_release(v10);
      if ( !v6 )
        break;
    }
    while ( v11++ < a3 );
    ++self->_mutations;
    v14 = objc_retainAutoreleasedReturnValue(-[GCDLinkedListNode next](v6, "next"));
    -[GCDLinkedListNode setNext:](v10, "setNext:", v14);
    objc_release(v14);
    v15 = objc_retainAutoreleasedReturnValue(-[GCDLinkedListNode next](v6, "next"));
    objc_release(v15);
    if ( !v15 )
    {
      v10 = objc_retain(v10);
      tail = self->_tail;
      self->_tail = v10;
LABEL_15:
      objc_release(tail);
    }
  }
  -[GCDLinkedListNode setNext:](v6, "setNext:", 0);
  --self->_count;
  objc_release(v6);
  objc_release(v10);
}
