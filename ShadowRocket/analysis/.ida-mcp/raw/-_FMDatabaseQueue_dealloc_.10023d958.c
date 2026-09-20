// -[FMDatabaseQueue dealloc] @ 0x10023d958
void __cdecl -[FMDatabaseQueue dealloc](FMDatabaseQueue *self, SEL a2)
{
  OS_dispatch_queue *queue; // x0
  objc_super v4; // [xsp+0h] [xbp-20h] BYREF

  queue = self->_queue;
  if ( queue )
  {
    self->_queue = 0;
    objc_release(queue);
  }
  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___FMDatabaseQueue;
  -[FMDatabaseQueue dealloc](&v4, "dealloc");
}
