// -[DLWScriptTaskQueue init] @ 0x1001aca38
DLWScriptTaskQueue *__cdecl -[DLWScriptTaskQueue init](DLWScriptTaskQueue *self, SEL a2)
{
  DLWScriptTaskQueue *v2; // x0
  DLWScriptTaskQueue *v3; // x19
  DLWScriptQueueNode *head; // x0
  DLWScriptQueueNode *tail; // x0
  objc_super v7; // [xsp+0h] [xbp-20h] BYREF

  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___DLWScriptTaskQueue;
  v2 = -[DLWScriptTaskQueue init](&v7, "init");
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
  }
  return v3;
}
