// -[DLWLwipRouteManager dealloc] @ 0x100029b20
void __cdecl -[DLWLwipRouteManager dealloc](DLWLwipRouteManager *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  CFRelease(self->rawMap);
  CFRelease(self->shadowMap);
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWLwipRouteManager;
  -[DLWLwipRouteManager dealloc](&v3, "dealloc");
}
