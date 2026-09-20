// -[FMDatabasePool dealloc] @ 0x10023ca74
void __cdecl -[FMDatabasePool dealloc](FMDatabasePool *self, SEL a2)
{
  OS_dispatch_queue *lockQueue; // x0
  objc_super v4; // [xsp+0h] [xbp-20h] BYREF

  self->_delegate = 0;
  lockQueue = self->_lockQueue;
  if ( lockQueue )
  {
    self->_lockQueue = 0;
    objc_release(lockQueue);
  }
  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___FMDatabasePool;
  -[FMDatabasePool dealloc](&v4, "dealloc");
}
