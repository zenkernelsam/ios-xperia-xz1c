// -[DLWSSHSession performInvalidate] @ 0x1000e5884 size=0x60
void __cdecl -[DLWSSHSession performInvalidate](DLWSSHSession *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWSSHSession;
  -[DLWMuxSession performInvalidate](&v3, "performInvalidate");
  self->flags |= 0x10u;
  -[DLWSSHSession closeWithReason:](self, "closeWithReason:", 0);
}