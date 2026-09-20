// -[DLWMuxSocket dealloc] @ 0x10004cbc4
void __cdecl -[DLWMuxSocket dealloc](DLWMuxSocket *self, SEL a2)
{
  NSObject *socketQueue; // x0
  OS_dispatch_queue *delegateQueue; // x0
  OS_dispatch_queue *v5; // x0
  objc_super v6; // [xsp+8h] [xbp-48h] BYREF
  _QWORD block[5]; // [xsp+18h] [xbp-38h] BYREF

  self->flags |= 0x8000u;
  if ( (unsigned int)sub_10000A884(self, a2) )
  {
    -[DLWMuxSocket closeWithError:](self, "closeWithError:", 0);
  }
  else
  {
    socketQueue = (NSObject *)self->socketQueue;
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_10004CC90;
    block[3] = &unk_100718448;
    block[4] = self;
    dispatch_sync(socketQueue, block);
  }
  objc_storeWeak((id *)&self->delegate, 0);
  -[DLWMuxSocket updateDelegateFlags](self, "updateDelegateFlags");
  delegateQueue = self->delegateQueue;
  self->delegateQueue = 0;
  objc_release(delegateQueue);
  v5 = self->socketQueue;
  self->socketQueue = 0;
  objc_release(v5);
  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWMuxSocket;
  -[DLWMuxSocket dealloc](&v6, "dealloc");
}
