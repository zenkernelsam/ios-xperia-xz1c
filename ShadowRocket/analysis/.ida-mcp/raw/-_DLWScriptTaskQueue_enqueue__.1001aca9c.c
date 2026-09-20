// -[DLWScriptTaskQueue enqueue:] @ 0x1001aca9c
void __cdecl -[DLWScriptTaskQueue enqueue:](DLWScriptTaskQueue *self, SEL a2, id a3)
{
  id v4; // x21
  __int64 v5; // x1
  DLWScriptQueueNode *v6; // x20
  DLWScriptQueueNode *tail; // x0
  DLWScriptQueueNode *v8; // x0

  if ( a3 )
  {
    v4 = objc_retain(a3);
    v6 = (DLWScriptQueueNode *)objc_opt_new(&OBJC_CLASS___DLWScriptQueueNode, v5);
    -[DLWScriptQueueNode setValue:](v6, "setValue:", v4);
    objc_release(v4);
    -[DLWScriptQueueNode setNext:](v6, "setNext:", 0);
    tail = self->_tail;
    if ( tail )
      -[DLWScriptQueueNode setNext:](tail, "setNext:", v6);
    else
      objc_storeStrong((id *)&self->_head, v6);
    v8 = self->_tail;
    self->_tail = v6;
    objc_release(v8);
    ++self->_count;
  }
}
