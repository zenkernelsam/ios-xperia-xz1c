// -[_GCDLinkedMap bringNodeToTail:] @ 0x10022e32c
void __cdecl -[_GCDLinkedMap bringNodeToTail:](_GCDLinkedMap *self, SEL a2, id a3)
{
  _GCDLinkedMapNode *v5; // x0
  _GCDLinkedMapNode *v6; // x20
  _GCDLinkedMapNode **p_tail; // x22
  _GCDLinkedMapNode **p_head; // x21
  _GCDLinkedMapNode *head; // t1
  _GCDLinkedMapNode *next; // x1
  _GCDLinkedMapNode *prev; // x8

  v5 = (_GCDLinkedMapNode *)objc_retain(a3);
  v6 = v5;
  p_tail = &self->_tail;
  if ( self->_tail != v5 )
  {
    head = self->_head;
    p_head = &self->_head;
    next = v5->_next;
    if ( head == v5 )
    {
      objc_storeStrong((id *)p_head, next);
      (*p_head)->_prev = 0;
    }
    else
    {
      prev = v5->_prev;
      if ( next )
        next->_prev = prev;
      if ( prev )
        prev->_next = v5->_next;
    }
    v6->_prev = *p_tail;
    v6->_next = 0;
    if ( *p_tail )
      (*p_tail)->_next = v6;
    objc_storeStrong((id *)p_tail, a3);
    if ( !*p_head )
      objc_storeStrong((id *)p_head, a3);
  }
  objc_release(v6);
}
