// -[_GCDLinkedMap insertNodeAtTail:] @ 0x10022e1f0
void __cdecl -[_GCDLinkedMap insertNodeAtTail:](_GCDLinkedMap *self, SEL a2, id a3)
{
  _GCDLinkedMapNode *v5; // x19
  _GCDLinkedMapNode **p_tail; // x0
  _GCDLinkedMapNode *tail; // x8
  _GCDLinkedMapNode *v8; // x8

  v5 = (_GCDLinkedMapNode *)objc_retain(a3);
  CFDictionarySetValue(self->_dic, v5->_key, v5);
  p_tail = &self->_tail;
  tail = self->_tail;
  ++self->_totalCount;
  if ( tail )
  {
    v5->_prev = tail;
    (*p_tail)->_next = v5;
  }
  else
  {
    objc_storeStrong((id *)p_tail, a3);
    p_tail = &self->_head;
  }
  v8 = *p_tail;
  *p_tail = v5;
  objc_release(v8);
}
