// -[DLWServerNotify notify] @ 0x100100484
void __cdecl -[DLWServerNotify notify](DLWServerNotify *self, SEL a2)
{
  NSFileHandle *v3; // x19
  NSFileHandle *v4; // x21
  NSData *v5; // x19
  id v6; // x20
  _QWORD v7[5]; // [xsp+0h] [xbp-50h] BYREF
  id v8; // [xsp+28h] [xbp-28h]

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServerNotify fileHandle](self, "fileHandle"));
  -[NSFileHandle seekToFileOffset:](v3, "seekToFileOffset:", 0);
  objc_release(v3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServerNotify fileHandle](self, "fileHandle"));
  v5 = objc_retainAutoreleasedReturnValue(-[NSFileHandle readDataToEndOfFile](v4, "readDataToEndOfFile"));
  objc_release(v4);
  if ( -[NSData length](v5, "length") )
  {
    v7[0] = _NSConcreteStackBlock;
    v7[1] = 3254779904LL;
    v7[2] = sub_100100580;
    v7[3] = &unk_1007186A0;
    v7[4] = self;
    v8 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSString), "initWithData:encoding:", v5, 4);
    v6 = objc_retain(v8);
    dispatch_async((dispatch_queue_t)&_dispatch_main_q, v7);
    objc_release(v8);
    objc_release(v6);
  }
  objc_release(v5);
}
