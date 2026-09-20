// -[DLWNetworkUsage init] @ 0x1000cb870
DLWNetworkUsage *__cdecl -[DLWNetworkUsage init](DLWNetworkUsage *self, SEL a2)
{
  DLWNetworkUsage *v2; // x0
  DLWNetworkUsage *v3; // x19
  NSObject *v4; // x20
  dispatch_queue_t v5; // x0
  OS_dispatch_queue *queue; // x8
  dispatch_source_t v7; // x0
  OS_dispatch_source *flushTimer; // x8
  NSObject *v9; // x21
  __int64 v10; // x1
  __int64 v11; // x0
  DLWNetworkStats *stats; // x8
  NSObject *v13; // x21
  _QWORD block[4]; // [xsp+8h] [xbp-A8h] BYREF
  id v16; // [xsp+28h] [xbp-88h]
  _QWORD handler[4]; // [xsp+30h] [xbp-80h] BYREF
  id v18; // [xsp+50h] [xbp-60h] BYREF
  id location; // [xsp+58h] [xbp-58h] BYREF
  objc_super v20; // [xsp+60h] [xbp-50h] BYREF

  v20.receiver = self;
  v20.super_class = (Class)&OBJC_CLASS___DLWNetworkUsage;
  v2 = -[DLWNetworkUsage init](&v20, "init");
  v3 = v2;
  if ( v2 )
  {
    v2->IsOnSocketQueueOrTargetQueueKey = &v2->IsOnSocketQueueOrTargetQueueKey;
    v4 = objc_retainAutoreleasedReturnValue(dispatch_queue_attr_make_with_qos_class(0, QOS_CLASS_BACKGROUND, 0));
    v5 = dispatch_queue_create("DLWNetworkUsage.queue", v4);
    queue = v3->queue;
    v3->queue = (OS_dispatch_queue *)v5;
    objc_release(queue);
    dispatch_queue_set_specific((dispatch_queue_t)v3->queue, v3->IsOnSocketQueueOrTargetQueueKey, v3, 0);
    objc_initWeak(&location, v3);
    v7 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_timer, 0, 0, (dispatch_queue_t)v3->queue);
    flushTimer = v3->flushTimer;
    v3->flushTimer = (OS_dispatch_source *)v7;
    objc_release(flushTimer);
    dispatch_source_set_timer((dispatch_source_t)v3->flushTimer, 0xFFFFFFFFFFFFFFFFLL, 0xFFFFFFFFFFFFFFFFLL, 0);
    v9 = (NSObject *)v3->flushTimer;
    handler[0] = _NSConcreteStackBlock;
    handler[1] = 3254779904LL;
    handler[2] = sub_1000CBA54;
    handler[3] = &unk_100718478;
    objc_copyWeak(&v18, &location);
    dispatch_source_set_event_handler(v9, handler);
    dispatch_resume((dispatch_object_t)v3->flushTimer);
    v11 = objc_opt_new(&OBJC_CLASS___DLWNetworkStats, v10);
    stats = v3->stats;
    v3->stats = (DLWNetworkStats *)v11;
    objc_release(stats);
    v13 = (NSObject *)v3->queue;
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_1000CBA94;
    block[3] = &unk_100718448;
    v16 = objc_retain(v3);
    dispatch_async(v13, block);
    objc_release(v16);
    objc_destroyWeak(&v18);
    objc_destroyWeak(&location);
    objc_release(v4);
  }
  return v3;
}
