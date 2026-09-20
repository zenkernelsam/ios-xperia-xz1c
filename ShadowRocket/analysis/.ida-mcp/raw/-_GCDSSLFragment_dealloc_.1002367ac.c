// -[GCDSSLFragment dealloc] @ 0x1002367ac
void __cdecl -[GCDSSLFragment dealloc](GCDSSLFragment *self, SEL a2)
{
  OS_dispatch_source *timer; // x0
  OS_dispatch_source *v4; // x0
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  timer = self->_timer;
  if ( timer )
  {
    dispatch_source_cancel((dispatch_source_t)timer);
    v4 = self->_timer;
    self->_timer = 0;
    objc_release(v4);
  }
  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___GCDSSLFragment;
  -[GCDSSLFragment dealloc](&v5, "dealloc");
}
