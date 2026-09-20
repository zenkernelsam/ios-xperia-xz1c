// -[DLWTcpSocket dealloc] @ 0x10015a740
void __cdecl -[DLWTcpSocket dealloc](DLWTcpSocket *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  self->nw_flags |= 2u;
  -[DLWTcpSocket invalidateForFinalRelease](self, "invalidateForFinalRelease");
  dispatch_queue_set_specific((dispatch_queue_t)self->_localSocketQueue, self->IsOnSocketQueueOrTargetQueueKey, 0, 0);
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWTcpSocket;
  -[DLWTcpSocket dealloc](&v3, "dealloc");
}
