// -[DLWScriptTaskQueue dequeue] @ 0x1001acb38
id __cdecl -[DLWScriptTaskQueue dequeue](DLWScriptTaskQueue *self, SEL a2)
{
  DLWScriptQueueNode *head; // x0
  id v4; // x20
  DLWScriptQueueNode *v5; // x0
  DLWScriptQueueNode *v6; // x8
  DLWScriptQueueNode *tail; // x0

  head = self->_head;
  if ( head )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptQueueNode value](head, "value"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptQueueNode next](self->_head, "next"));
    v6 = self->_head;
    self->_head = v5;
    objc_release(v6);
    if ( !self->_head )
    {
      tail = self->_tail;
      self->_tail = 0;
      objc_release(tail);
    }
    --self->_count;
  }
  else
  {
    v4 = 0;
  }
  return objc_autoreleaseReturnValue(v4);
}
