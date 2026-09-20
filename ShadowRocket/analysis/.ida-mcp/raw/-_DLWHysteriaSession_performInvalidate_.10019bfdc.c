// -[DLWHysteriaSession performInvalidate] @ 0x10019bfdc size=0x5c
void __cdecl -[DLWHysteriaSession performInvalidate](DLWHysteriaSession *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWHysteriaSession;
  -[DLWMuxSession performInvalidate](&v3, "performInvalidate");
  self->flags |= 0x20u;
  -[DLWHysteriaSession cleanup](self, "cleanup");
}