// -[DLWLowSocket dealloc] @ 0x10002859c size=0x68
void __cdecl -[DLWLowSocket dealloc](DLWLowSocket *self, SEL a2)
{
  DLWDNSQueryScheduler *v3; // x20
  objc_super v4; // [xsp+0h] [xbp-20h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queryScheduler](self, "queryScheduler"));
  -[DLWDNSQueryScheduler removeAllQueries](v3, "removeAllQueries");
  objc_release(v3);
  -[DLWLowSocket setCache:](self, "setCache:", 0);
  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___DLWLowSocket;
  -[DLWLowSocket dealloc](&v4, "dealloc");
}