// -[DLWWebKitRuntimePool dealloc] @ 0x100128218
void __cdecl -[DLWWebKitRuntimePool dealloc](DLWWebKitRuntimePool *self, SEL a2)
{
  OS_dispatch_source *cleanupTimer; // x0
  OS_dispatch_source *v4; // x0
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  cleanupTimer = self->_cleanupTimer;
  if ( cleanupTimer )
  {
    dispatch_source_cancel((dispatch_source_t)cleanupTimer);
    v4 = self->_cleanupTimer;
    self->_cleanupTimer = 0;
    objc_release(v4);
  }
  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWWebKitRuntimePool;
  -[DLWWebKitRuntimePool dealloc](&v5, "dealloc");
}
