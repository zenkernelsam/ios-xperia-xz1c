// -[DLWLwipRouteManager init] @ 0x100029a74
DLWLwipRouteManager *__cdecl -[DLWLwipRouteManager init](DLWLwipRouteManager *self, SEL a2)
{
  DLWLwipRouteManager *v2; // x19
  dispatch_queue_t v3; // x0
  OS_dispatch_queue *queue; // x8
  const __CFAllocator *Default; // x0
  const __CFAllocator *v6; // x0
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWLwipRouteManager;
  v2 = -[DLWLwipRouteManager init](&v8, "init");
  if ( v2 )
  {
    v3 = dispatch_queue_create("DLWLwipRouteManager.queue", 0);
    queue = v2->queue;
    v2->queue = (OS_dispatch_queue *)v3;
    objc_release(queue);
    Default = CFAllocatorGetDefault();
    v2->rawMap = CFDictionaryCreateMutable(Default, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    v6 = CFAllocatorGetDefault();
    v2->shadowMap = CFDictionaryCreateMutable(v6, 0, 0, &kCFTypeDictionaryValueCallBacks);
    sub_1001C2F70(&v2->incrementer);
  }
  return v2;
}
