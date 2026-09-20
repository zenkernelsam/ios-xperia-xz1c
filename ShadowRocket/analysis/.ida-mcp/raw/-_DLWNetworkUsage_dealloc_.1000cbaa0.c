// -[DLWNetworkUsage dealloc] @ 0x1000cbaa0
void __cdecl -[DLWNetworkUsage dealloc](DLWNetworkUsage *self, SEL a2)
{
  NSNotificationCenter *v3; // x20
  OS_dispatch_source *flushTimer; // x0
  OS_dispatch_source *v5; // x0
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(+[NSNotificationCenter defaultCenter](&OBJC_CLASS___NSNotificationCenter, "defaultCenter"));
  -[NSNotificationCenter removeObserver:](v3, "removeObserver:", self);
  objc_release(v3);
  flushTimer = self->flushTimer;
  if ( flushTimer )
  {
    dispatch_source_cancel((dispatch_source_t)flushTimer);
    v5 = self->flushTimer;
    self->flushTimer = 0;
    objc_release(v5);
  }
  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWNetworkUsage;
  -[DLWNetworkUsage dealloc](&v6, "dealloc");
}
