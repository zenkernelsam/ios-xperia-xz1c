// -[DLWMuxManager sleep] @ 0x10000c928
void __cdecl -[DLWMuxManager sleep](DLWMuxManager *self, SEL a2)
{
  CFAbsoluteTime Current; // d8
  OS_dispatch_queue *v4; // x20
  _QWORD v5[6]; // [xsp+0h] [xbp-50h] BYREF

  Current = CFAbsoluteTimeGetCurrent();
  v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxManager queue](self, "queue"));
  v5[0] = _NSConcreteStackBlock;
  v5[1] = 3254779904LL;
  v5[2] = sub_10000C9B4;
  v5[3] = &unk_100718800;
  v5[4] = self;
  *(CFAbsoluteTime *)&v5[5] = Current;
  dispatch_async((dispatch_queue_t)v4, v5);
  objc_release(v4);
}
