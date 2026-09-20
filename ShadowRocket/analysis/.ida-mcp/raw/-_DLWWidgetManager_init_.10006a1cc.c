// -[DLWWidgetManager init] @ 0x10006a1cc
DLWWidgetManager *__cdecl -[DLWWidgetManager init](DLWWidgetManager *self, SEL a2)
{
  DLWWidgetManager *v2; // x0
  DLWWidgetManager *v3; // x19
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWWidgetManager;
  v2 = -[DLWWidgetManager init](&v5, "init");
  v3 = v2;
  if ( v2 )
    -[DLWWidgetManager trigger](v2, "trigger");
  return v3;
}
