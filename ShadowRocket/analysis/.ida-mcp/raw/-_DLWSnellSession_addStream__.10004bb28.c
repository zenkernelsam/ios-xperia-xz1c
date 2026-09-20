// -[DLWSnellSession addStream:] @ 0x10004bb28 size=0xbc
void __cdecl -[DLWSnellSession addStream:](DLWSnellSession *self, SEL a2, id a3)
{
  unsigned int v4; // w20
  NSMutableIndexSet *v5; // x21
  OS_dispatch_queue *v6; // x21
  _QWORD v7[5]; // [xsp+0h] [xbp-50h] BYREF
  unsigned int v8; // [xsp+28h] [xbp-28h]

  v4 = (unsigned int)objc_msgSend(a3, "streamId");
  -[DLWMuxSession suspendIdleTimer](self, "suspendIdleTimer");
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession streamIds](self, "streamIds"));
  -[NSMutableIndexSet addIndex:](v5, "addIndex:", v4);
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  v7[0] = _NSConcreteStackBlock;
  v7[1] = 3254779904LL;
  v7[2] = sub_10004BBE4;
  v7[3] = &unk_100719848;
  v7[4] = self;
  v8 = v4;
  dispatch_async((dispatch_queue_t)v6, v7);
  objc_release(v6);
}