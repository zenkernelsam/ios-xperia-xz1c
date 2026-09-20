// -[_GCDLinkedMap removeAll] @ 0x10022e514
void __cdecl -[_GCDLinkedMap removeAll](_GCDLinkedMap *self, SEL a2)
{
  _GCDLinkedMapNode *head; // x0
  _GCDLinkedMapNode *tail; // x0
  __CFDictionary *dic; // x20
  const __CFAllocator *Default; // x0

  head = self->_head;
  self->_totalCount = 0;
  self->_head = 0;
  objc_release(head);
  tail = self->_tail;
  self->_tail = 0;
  objc_release(tail);
  if ( CFDictionaryGetCount(self->_dic) >= 1 )
  {
    dic = self->_dic;
    Default = CFAllocatorGetDefault();
    self->_dic = CFDictionaryCreateMutable(Default, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFRelease(dic);
  }
}
