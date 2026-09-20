// -[_GCDLinkedMap removeTailNode] @ 0x10022e484
id __cdecl -[_GCDLinkedMap removeTailNode](_GCDLinkedMap *self, SEL a2)
{
  _GCDLinkedMapNode *tail; // x19
  _GCDLinkedMapNode **p_tail; // x21
  _GCDLinkedMapNode *v5; // x0
  _GCDLinkedMapNode *head; // x9
  _GCDLinkedMapNode *v7; // x0
  _GCDLinkedMapNode *v8; // x0

  p_tail = &self->_tail;
  tail = self->_tail;
  if ( tail )
  {
    v5 = objc_retain(tail);
    CFDictionaryRemoveValue(self->_dic, self->_tail->_key);
    head = self->_head;
    --self->_totalCount;
    v7 = self->_tail;
    if ( head == v7 )
    {
      self->_tail = 0;
      objc_release(v7);
      v8 = self->_head;
      self->_head = 0;
      objc_release(v8);
    }
    else
    {
      objc_storeStrong((id *)p_tail, v7->_prev);
      (*p_tail)->_next = 0;
    }
  }
  return objc_autoreleaseReturnValue(tail);
}
