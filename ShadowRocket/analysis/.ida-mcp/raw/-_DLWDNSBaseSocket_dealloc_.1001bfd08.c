// -[DLWDNSBaseSocket dealloc] @ 0x1001bfd08 size=0x84
void __cdecl -[DLWDNSBaseSocket dealloc](DLWDNSBaseSocket *self, SEL a2)
{
  OS_dispatch_queue *v3; // x20
  OS_dispatch_queue *v4; // x20
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
    dispatch_queue_set_specific((dispatch_queue_t)v4, self->IsOnSocketQueueOrTargetQueueKey, 0, 0);
    objc_release(v4);
  }
  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWDNSBaseSocket;
  -[DLWDNSBaseSocket dealloc](&v5, "dealloc");
}