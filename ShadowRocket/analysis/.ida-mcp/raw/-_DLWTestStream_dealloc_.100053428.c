// -[DLWTestStream dealloc] @ 0x100053428
void __cdecl -[DLWTestStream dealloc](DLWTestStream *self, SEL a2)
{
  DLWBackend *v3; // x20
  DLWChainSocket *v4; // x20
  OS_dispatch_queue *v5; // x20
  OS_dispatch_queue *v6; // x20
  objc_super v7; // [xsp+0h] [xbp-20h] BYREF

  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x180);
  -[DLWTestStream cancelTimer](self, "cancelTimer");
  objc_storeWeak((id *)&self->_delegate, 0);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
  -[DLWBackend setDelegate:](v3, "setDelegate:", 0);
  objc_release(v3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
  -[DLWChainSocket setDelegate:](v4, "setDelegate:", 0);
  objc_release(v4);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](self, "queue"));
  objc_release(v5);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](self, "queue"));
    dispatch_queue_set_specific((dispatch_queue_t)v6, self->IsOnSocketQueueOrTargetQueueKey, 0, 0);
    objc_release(v6);
  }
  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___DLWTestStream;
  -[DLWTestStream dealloc](&v7, "dealloc");
}
