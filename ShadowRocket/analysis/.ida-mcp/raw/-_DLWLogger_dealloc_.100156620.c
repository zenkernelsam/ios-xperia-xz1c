// -[DLWLogger dealloc] @ 0x100156620
void __cdecl -[DLWLogger dealloc](DLWLogger *self, SEL a2)
{
  OS_dispatch_source *v3; // x20
  OS_dispatch_source *v4; // x20
  OS_dispatch_source *v5; // x20
  OS_dispatch_source *v6; // x20
  OS_dispatch_source *v7; // x20
  OS_dispatch_source *v8; // x20
  OS_dispatch_queue *v9; // x20
  objc_super v10; // [xsp+8h] [xbp-48h] BYREF
  _QWORD block[5]; // [xsp+18h] [xbp-38h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWLogger rollingTimer](self, "rollingTimer"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWLogger rollingTimer](self, "rollingTimer"));
    dispatch_source_cancel((dispatch_source_t)v4);
    objc_release(v4);
    -[DLWLogger setRollingTimer:](self, "setRollingTimer:", 0);
  }
  v5 = objc_retainAutoreleasedReturnValue(-[DLWLogger flushTimer](self, "flushTimer"));
  objc_release(v5);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWLogger flushTimer](self, "flushTimer"));
    dispatch_source_cancel((dispatch_source_t)v6);
    objc_release(v6);
    -[DLWLogger setFlushTimer:](self, "setFlushTimer:", 0);
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWLogger notifySource](self, "notifySource"));
  objc_release(v7);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWLogger notifySource](self, "notifySource"));
    dispatch_source_cancel((dispatch_source_t)v8);
    objc_release(v8);
    -[DLWLogger setNotifySource:](self, "setNotifySource:", 0);
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWLogger queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_100156788;
  block[3] = &unk_100718448;
  block[4] = self;
  dispatch_sync((dispatch_queue_t)v9, block);
  objc_release(v9);
  v10.receiver = self;
  v10.super_class = (Class)&OBJC_CLASS___DLWLogger;
  -[DLWLogger dealloc](&v10, "dealloc");
}
