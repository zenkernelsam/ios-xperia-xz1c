// -[DLWWidgetManager dealloc] @ 0x10006a938
void __cdecl -[DLWWidgetManager dealloc](DLWWidgetManager *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWWidgetManager cancel](self, "cancel");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWWidgetManager;
  -[DLWWidgetManager dealloc](&v3, "dealloc");
}
