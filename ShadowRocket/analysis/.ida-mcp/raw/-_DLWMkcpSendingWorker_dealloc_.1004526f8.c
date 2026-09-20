// -[DLWMkcpSendingWorker dealloc] @ 0x1004526f8
void __cdecl -[DLWMkcpSendingWorker dealloc](DLWMkcpSendingWorker *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWMkcpSendingWorker setClosed:](self, "setClosed:", 1);
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWMkcpSendingWorker;
  -[DLWMkcpSendingWorker dealloc](&v3, "dealloc");
}
