// -[DLWUdpSocket dealloc] @ 0x10001ed00
void __cdecl -[DLWUdpSocket dealloc](DLWUdpSocket *self, SEL a2)
{
  OS_dispatch_queue *v3; // x20
  OS_dispatch_queue *v4; // x20
  OS_dispatch_queue *v5; // x20
  objc_super v6; // [xsp+8h] [xbp-48h] BYREF
  _QWORD block[5]; // [xsp+18h] [xbp-38h] BYREF

  self->flags |= 0x40u;
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
  {
    -[DLWUdpSocket closeWithReason:](self, "closeWithReason:", CFSTR("dealloc"));
  }
  else
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_10001EE08;
    block[3] = &unk_100718448;
    block[4] = self;
    dispatch_sync((dispatch_queue_t)v3, block);
    objc_release(v3);
  }
  v4 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket queue](self, "queue"));
  objc_release(v4);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket queue](self, "queue"));
    dispatch_queue_set_specific((dispatch_queue_t)v5, self->IsOnSocketQueueOrTargetQueueKey, 0, 0);
    objc_release(v5);
  }
  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWUdpSocket;
  -[DLWUdpSocket dealloc](&v6, "dealloc");
}
