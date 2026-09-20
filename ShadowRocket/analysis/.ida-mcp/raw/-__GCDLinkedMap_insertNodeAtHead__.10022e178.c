// -[_GCDLinkedMap insertNodeAtHead:] @ 0x10022e178
void __cdecl -[_GCDLinkedMap insertNodeAtHead:](_GCDLinkedMap *self, SEL a2, id a3)
{
  _GCDLinkedMapNode *v5; // x20
  _GCDLinkedMapNode *head; // x8
  _GCDLinkedMapNode *v7; // x0

  v5 = (_GCDLinkedMapNode *)objc_retain(a3);
  CFDictionarySetValue(self->_dic, v5->_key, v5);
  head = self->_head;
  ++self->_totalCount;
  if ( head )
  {
    v5->_next = head;
    self->_head->_prev = v5;
  }
  else
  {
    objc_storeStrong((id *)&self->_tail, a3);
  }
  v7 = self->_head;
  self->_head = v5;
  objc_release(v7);
}
