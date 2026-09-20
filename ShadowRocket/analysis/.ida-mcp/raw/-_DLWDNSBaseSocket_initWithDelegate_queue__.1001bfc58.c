// -[DLWDNSBaseSocket initWithDelegate:queue:] @ 0x1001bfc58 size=0xb0
DLWDNSBaseSocket *__cdecl -[DLWDNSBaseSocket initWithDelegate:queue:](DLWDNSBaseSocket *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  NSObject *v7; // x20
  DLWDNSBaseSocket *v8; // x0
  DLWDNSBaseSocket *v9; // x21
  objc_super v11; // [xsp+0h] [xbp-30h] BYREF

  v6 = objc_retain(a3);
  v7 = (NSObject *)objc_retain(a4);
  v11.receiver = self;
  v11.super_class = (Class)&OBJC_CLASS___DLWDNSBaseSocket;
  v8 = -[DLWDNSBaseSocket init](&v11, "init");
  v9 = v8;
  if ( v8 )
  {
    -[DLWDNSBaseSocket setDelegate:](v8, "setDelegate:", v6);
    -[DLWDNSBaseSocket setQueue:](v9, "setQueue:", v7);
    v9->IsOnSocketQueueOrTargetQueueKey = &v9->IsOnSocketQueueOrTargetQueueKey;
    dispatch_queue_set_specific(v7, &v9->IsOnSocketQueueOrTargetQueueKey, v9, 0);
  }
  objc_release(v7);
  objc_release(v6);
  return v9;
}