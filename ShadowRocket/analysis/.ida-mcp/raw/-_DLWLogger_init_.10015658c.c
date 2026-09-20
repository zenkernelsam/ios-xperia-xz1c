// -[DLWLogger init] @ 0x10015658c
DLWLogger *__cdecl -[DLWLogger init](DLWLogger *self, SEL a2)
{
  DLWLogger *v2; // x19
  NSObject *v3; // x20
  dispatch_queue_t v4; // x0
  OS_dispatch_queue *queue; // x8
  objc_super v7; // [xsp+0h] [xbp-20h] BYREF

  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___DLWLogger;
  v2 = -[DLWLogger init](&v7, "init");
  if ( v2 )
  {
    v3 = objc_retainAutoreleasedReturnValue(dispatch_queue_attr_make_with_qos_class(0, QOS_CLASS_BACKGROUND, 0));
    v4 = dispatch_queue_create("DLWLogger.queue", v3);
    queue = v2->_queue;
    v2->_queue = (OS_dispatch_queue *)v4;
    objc_release(queue);
    v2->_flushInterval = 1.0;
    objc_release(v3);
  }
  return v2;
}
