// -[_GCDLinkedMap removeNode:] @ 0x10022e3e4
void __cdecl -[_GCDLinkedMap removeNode:](_GCDLinkedMap *self, SEL a2, id a3)
{
  _GCDLinkedMapNode *v4; // x19
  _GCDLinkedMapNode *next; // x9
  _GCDLinkedMapNode *prev; // x8
  id *p_prev; // x21
  _GCDLinkedMapNode **p_tail; // x20
  _GCDLinkedMapNode *tail; // t1

  v4 = (_GCDLinkedMapNode *)objc_retain(a3);
  CFDictionaryRemoveValue(self->_dic, v4->_key);
  --self->_totalCount;
  next = v4->_next;
  p_prev = (id *)&v4->_prev;
  prev = v4->_prev;
  if ( next )
    next->_prev = prev;
  if ( prev )
    prev->_next = v4->_next;
  if ( self->_head == v4 )
    objc_storeStrong((id *)&self->_head, v4->_next);
  tail = self->_tail;
  p_tail = &self->_tail;
  if ( tail == v4 )
    objc_storeStrong((id *)p_tail, *p_prev);
  *p_prev = 0;
  v4->_next = 0;
  objc_release(v4);
}
