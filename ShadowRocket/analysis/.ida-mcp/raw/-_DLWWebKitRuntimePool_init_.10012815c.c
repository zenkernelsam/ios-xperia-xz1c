// -[DLWWebKitRuntimePool init] @ 0x10012815c
DLWWebKitRuntimePool *__cdecl -[DLWWebKitRuntimePool init](DLWWebKitRuntimePool *self, SEL a2)
{
  DLWWebKitRuntimePool *v2; // x19
  NSMutableArray *v3; // x0
  NSMutableArray *pool; // x8
  __int64 v5; // x1
  __int64 v6; // x0
  NSMutableDictionary *map; // x8
  dispatch_queue_t v8; // x0
  OS_dispatch_queue *queue; // x8
  objc_super v11; // [xsp+0h] [xbp-20h] BYREF

  v11.receiver = self;
  v11.super_class = (Class)&OBJC_CLASS___DLWWebKitRuntimePool;
  v2 = -[DLWWebKitRuntimePool init](&v11, "init");
  if ( v2 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
    pool = v2->_pool;
    v2->_pool = v3;
    objc_release(pool);
    v6 = objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v5);
    map = v2->_map;
    v2->_map = (NSMutableDictionary *)v6;
    objc_release(map);
    v8 = dispatch_queue_create("DLWWebKitRuntimePool.queue", 0);
    queue = v2->_queue;
    v2->_queue = (OS_dispatch_queue *)v8;
    objc_release(queue);
    v2->_maxPoolSize = 1;
    v2->_idleTimeout = 60.0;
    -[DLWWebKitRuntimePool setupNotificationListeners](v2, "setupNotificationListeners");
  }
  return v2;
}
