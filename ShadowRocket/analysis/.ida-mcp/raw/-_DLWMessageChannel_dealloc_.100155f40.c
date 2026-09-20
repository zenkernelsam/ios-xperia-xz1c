// -[DLWMessageChannel dealloc] @ 0x100155f40
void __cdecl -[DLWMessageChannel dealloc](DLWMessageChannel *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWMessageChannel stopListening](self, "stopListening");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWMessageChannel;
  -[DLWMessageChannel dealloc](&v3, "dealloc");
}
