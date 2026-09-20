// -[GCDLinkedListQueue popObject] @ 0x10022d3b8
id __cdecl -[GCDLinkedListQueue popObject](GCDLinkedListQueue *self, SEL a2)
{
  GCDLinkedListNode *head; // x0
  id v4; // x19
  GCDLinkedListNode *v5; // x0
  GCDLinkedListNode *v6; // x8
  GCDLinkedListNode *tail; // x0

  head = self->_head;
  if ( head )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[GCDLinkedListNode value](head, "value"));
    v5 = objc_retainAutoreleasedReturnValue(-[GCDLinkedListNode next](self->_head, "next"));
    v6 = self->_head;
    self->_head = v5;
    objc_release(v6);
    *(int64x2_t *)&self->_count = vaddq_s64(*(int64x2_t *)&self->_count, (int64x2_t)xmmword_1005C9400);
    if ( !self->_head )
    {
      tail = self->_tail;
      self->_tail = 0;
      objc_release(tail);
    }
  }
  else
  {
    v4 = 0;
  }
  return objc_autoreleaseReturnValue(v4);
}
