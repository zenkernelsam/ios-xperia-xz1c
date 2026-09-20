// -[DLWScriptRequest dealloc] @ 0x100015634
void __cdecl -[DLWScriptRequest dealloc](DLWScriptRequest *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWScriptRequest invalidate](self, "invalidate");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWScriptRequest;
  -[DLWScriptRequest dealloc](&v3, "dealloc");
}
