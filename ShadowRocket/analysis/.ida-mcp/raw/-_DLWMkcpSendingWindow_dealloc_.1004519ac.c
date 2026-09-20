// -[DLWMkcpSendingWindow dealloc] @ 0x1004519ac
void __cdecl -[DLWMkcpSendingWindow dealloc](DLWMkcpSendingWindow *self, SEL a2)
{
  NSMutableArray *v3; // x20
  objc_super v4; // [xsp+0h] [xbp-20h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWindow cache](self, "cache"));
  -[NSMutableArray removeAllObjects](v3, "removeAllObjects");
  objc_release(v3);
  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___DLWMkcpSendingWindow;
  -[DLWMkcpSendingWindow dealloc](&v4, "dealloc");
}
