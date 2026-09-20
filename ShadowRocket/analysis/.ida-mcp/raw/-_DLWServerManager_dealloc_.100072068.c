// -[DLWServerManager dealloc] @ 0x100072068
void __cdecl -[DLWServerManager dealloc](DLWServerManager *self, SEL a2)
{
  NSNotificationCenter *v3; // x20
  objc_super v4; // [xsp+0h] [xbp-20h] BYREF

  -[DLWServerManager _sourceCancelHandler](self, "_sourceCancelHandler");
  v3 = objc_retainAutoreleasedReturnValue(+[NSNotificationCenter defaultCenter](&OBJC_CLASS___NSNotificationCenter, "defaultCenter"));
  -[NSNotificationCenter removeObserver:](v3, "removeObserver:", self);
  objc_release(v3);
  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___DLWServerManager;
  -[DLWServerManager dealloc](&v4, "dealloc");
}
