// -[GCDLinkedListQueue init] @ 0x10022d26c
GCDLinkedListQueue *__cdecl -[GCDLinkedListQueue init](GCDLinkedListQueue *self, SEL a2)
{
  GCDLinkedListQueue *v2; // x0
  GCDLinkedListQueue *v3; // x19
  GCDLinkedListNode *head; // x0
  GCDLinkedListNode *tail; // x0
  objc_super v7; // [xsp+0h] [xbp-20h] BYREF

  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___GCDLinkedListQueue;
  v2 = -[GCDLinkedListQueue init](&v7, "init");
  v3 = v2;
  if ( v2 )
  {
    head = v2->_head;
    v3->_head = 0;
    objc_release(head);
    tail = v3->_tail;
    v3->_tail = 0;
    objc_release(tail);
    v3->_count = 0;
    v3->_mutations = 0;
  }
  return v3;
}
