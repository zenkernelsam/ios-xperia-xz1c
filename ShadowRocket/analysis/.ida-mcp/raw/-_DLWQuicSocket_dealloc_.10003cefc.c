// -[DLWQuicSocket dealloc] @ 0x10003cefc
void __cdecl -[DLWQuicSocket dealloc](DLWQuicSocket *self, SEL a2)
{
  NSObject *socketQueue; // x0
  OS_dispatch_queue *delegateQueue; // x0
  NSObject *v5; // x0
  objc_super v6; // [xsp+8h] [xbp-48h] BYREF
  _QWORD block[5]; // [xsp+18h] [xbp-38h] BYREF

  self->flags |= 0x10000u;
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
  {
    -[DLWQuicSocket closeWithError:](self, "closeWithError:", 0);
  }
  else
  {
    socketQueue = (NSObject *)self->socketQueue;
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_10003CFDC;
    block[3] = &unk_100718448;
    block[4] = self;
    dispatch_sync(socketQueue, block);
  }
  objc_storeWeak((id *)&self->delegate, 0);
  delegateQueue = self->delegateQueue;
  self->delegateQueue = 0;
  objc_release(delegateQueue);
  v5 = (NSObject *)self->socketQueue;
  if ( v5 )
  {
    dispatch_queue_set_specific(v5, self->IsOnSocketQueueOrTargetQueueKey, 0, 0);
    v5 = (NSObject *)self->socketQueue;
  }
  self->socketQueue = 0;
  objc_release(v5);
  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWQuicSocket;
  -[DLWQuicSocket dealloc](&v6, "dealloc");
}
