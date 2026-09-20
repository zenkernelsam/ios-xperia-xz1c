// -[DLWProxyStream dealloc] @ 0x100191978
void __cdecl -[DLWProxyStream dealloc](DLWProxyStream *self, SEL a2)
{
  DLWLogger *v3; // x20
  NSNumber *v4; // x21
  OS_dispatch_queue *v5; // x20
  OS_dispatch_queue *v6; // x20
  objc_super v7; // [xsp+10h] [xbp-30h] BYREF

  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x100);
  if ( !-[DLWProxyStream teardownComplete](self, "teardownComplete") && byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    -[DLWLogger log:format:](v3, "log:format:", 0, CFSTR("proxy stream <%@> dealloc before teardown"), v4);
    objc_release(v4);
    objc_release(v3);
  }
  v5 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](self, "queue"));
  objc_release(v5);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](self, "queue"));
    dispatch_queue_set_specific((dispatch_queue_t)v6, self->IsOnSocketQueueOrTargetQueueKey, 0, 0);
    objc_release(v6);
  }
  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___DLWProxyStream;
  -[DLWScriptStream dealloc](&v7, "dealloc");
}
