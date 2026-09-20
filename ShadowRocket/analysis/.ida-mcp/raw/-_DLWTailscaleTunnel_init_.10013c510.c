// -[DLWTailscaleTunnel init] @ 0x10013c510 size=0x70
DLWTailscaleTunnel *__cdecl -[DLWTailscaleTunnel init](DLWTailscaleTunnel *self, SEL a2)
{
  DLWTailscaleTunnel *v2; // x0
  DLWTailscaleTunnel *v3; // x19
  dispatch_queue_t v4; // x0
  OS_dispatch_queue *queue; // x8
  objc_super v7; // [xsp+0h] [xbp-20h] BYREF

  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___DLWTailscaleTunnel;
  v2 = -[DLWTailscaleTunnel init](&v7, "init");
  v3 = v2;
  if ( v2 )
  {
    *(_DWORD *)&v2->_routeAvailable = 0x10000;
    v4 = dispatch_queue_create("DLWTailscaleTunnel.queue", 0);
    queue = v3->_queue;
    v3->_queue = (OS_dispatch_queue *)v4;
    objc_release(queue);
  }
  return v3;
}