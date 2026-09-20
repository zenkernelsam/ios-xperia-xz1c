// -[DLWHTTP3Session performInvalidate] @ 0x100055244 size=0x5c
void __cdecl -[DLWHTTP3Session performInvalidate](DLWHTTP3Session *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWHTTP3Session;
  -[DLWMuxSession performInvalidate](&v3, "performInvalidate");
  self->flags |= 2u;
  -[DLWHTTP3Session cleanup](self, "cleanup");
}