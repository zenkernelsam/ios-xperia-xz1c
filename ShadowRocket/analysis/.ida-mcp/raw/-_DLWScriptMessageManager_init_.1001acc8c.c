// -[DLWScriptMessageManager init] @ 0x1001acc8c
DLWScriptMessageManager *__cdecl -[DLWScriptMessageManager init](DLWScriptMessageManager *self, SEL a2)
{
  DLWScriptMessageManager *v2; // x0
  __int64 v3; // x1
  DLWScriptMessageManager *v4; // x19
  __int64 v5; // x0
  DLWScriptTaskQueue *taskQueue; // x8
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWScriptMessageManager;
  v2 = -[DLWScriptMessageManager init](&v8, "init");
  v4 = v2;
  if ( v2 )
  {
    v2->_taskCount = 0;
    v5 = objc_opt_new(&OBJC_CLASS___DLWScriptTaskQueue, v3);
    taskQueue = v4->_taskQueue;
    v4->_taskQueue = (DLWScriptTaskQueue *)v5;
    objc_release(taskQueue);
  }
  return v4;
}
