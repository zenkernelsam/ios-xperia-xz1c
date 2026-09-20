// -[DLWRoutingManager init] @ 0x100149e40
DLWRoutingManager *__cdecl -[DLWRoutingManager init](DLWRoutingManager *self, SEL a2)
{
  DLWRoutingManager *v2; // x0
  DLWRoutingManager *v3; // x19
  DLWSentinel *v4; // x0
  DLWSentinel *sentinel; // x8
  id v6; // x20
  dispatch_queue_t v7; // x0
  OS_dispatch_queue *queue; // x8
  id v9; // x20
  NSObject *v10; // x20
  objc_super v12; // [xsp+0h] [xbp-30h] BYREF

  v12.receiver = self;
  v12.super_class = (Class)&OBJC_CLASS___DLWRoutingManager;
  v2 = -[DLWRoutingManager init](&v12, "init");
  v3 = v2;
  if ( v2 )
  {
    v2->_lastRoutingType = 0x7FFFFFFFFFFFFFFFLL;
    v4 = objc_alloc_init(&OBJC_CLASS___DLWSentinel);
    sentinel = v3->_sentinel;
    v3->_sentinel = v4;
    objc_release(sentinel);
    v6 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
    v3->_broken = (unsigned __int8)objc_msgSend(v6, "boolForKey:", CFSTR("IdentifierMismatch"));
    objc_release(v6);
    v7 = dispatch_queue_create("DLWRoutingManager.queue", 0);
    queue = v3->_queue;
    v3->_queue = (OS_dispatch_queue *)v7;
    objc_release(queue);
    v9 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
    v3->_fallback = (unsigned __int8)objc_msgSend(
                                       v9,
                                       "boolForKey:",
                                       CFSTR("group.com.liguangming.FallbackServerEnabled"));
    objc_release(v9);
    v3->IsOnTargetQueueKey = &v3->IsOnTargetQueueKey;
    v10 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager queue](v3, "queue"));
    dispatch_queue_set_specific(v10, v3->IsOnTargetQueueKey, v3, 0);
    objc_release(v10);
  }
  return v3;
}
