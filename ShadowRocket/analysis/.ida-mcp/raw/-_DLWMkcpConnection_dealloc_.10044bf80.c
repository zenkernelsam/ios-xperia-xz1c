// -[DLWMkcpConnection dealloc] @ 0x10044bf80
void __cdecl -[DLWMkcpConnection dealloc](DLWMkcpConnection *self, SEL a2)
{
  OS_dispatch_queue *v3; // x20
  OS_dispatch_queue *v4; // x20
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  -[DLWMkcpConnection disconnect](self, "disconnect");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection queue](self, "queue"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection queue](self, "queue"));
    dispatch_queue_set_specific((dispatch_queue_t)v4, self->IsOnSocketQueueOrTargetQueueKey, 0, 0);
    objc_release(v4);
  }
  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWMkcpConnection;
  -[DLWMkcpConnection dealloc](&v5, "dealloc");
}
