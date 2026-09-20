// -[_GCDLinkedMap bringNodeToHead:] @ 0x10022e274
void __cdecl -[_GCDLinkedMap bringNodeToHead:](_GCDLinkedMap *self, SEL a2, id a3)
{
  _GCDLinkedMapNode *v5; // x0
  _GCDLinkedMapNode *v6; // x20
  _GCDLinkedMapNode **p_head; // x22
  _GCDLinkedMapNode **p_tail; // x21
  _GCDLinkedMapNode *tail; // t1
  _GCDLinkedMapNode *prev; // x8
  _GCDLinkedMapNode *next; // x9
  _GCDLinkedMapNode *v12; // x9
  _GCDLinkedMapNode *v13; // x8

  v5 = (_GCDLinkedMapNode *)objc_retain(a3);
  v6 = v5;
  p_head = &self->_head;
  if ( self->_head == v5 )
    goto LABEL_13;
  tail = self->_tail;
  p_tail = &self->_tail;
  if ( tail == v5 )
  {
    objc_storeStrong((id *)p_tail, v5->_prev);
    v12 = 0;
    prev = *p_tail;
  }
  else
  {
    prev = v5->_prev;
    next = v5->_next;
    if ( next )
      next->_prev = prev;
    if ( !prev )
      goto LABEL_9;
    v12 = v5->_next;
  }
  prev->_next = v12;
LABEL_9:
  v13 = *p_head;
  v6->_prev = 0;
  v6->_next = v13;
  if ( *p_head )
    (*p_head)->_prev = v6;
  objc_storeStrong((id *)p_head, a3);
  if ( !*p_tail )
    objc_storeStrong((id *)p_tail, a3);
LABEL_13:
  objc_release(v6);
}
