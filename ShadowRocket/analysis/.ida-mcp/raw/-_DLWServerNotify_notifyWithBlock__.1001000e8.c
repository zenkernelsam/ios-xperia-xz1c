// -[DLWServerNotify notifyWithBlock:] @ 0x1001000e8
DLWServerNotify *__cdecl -[DLWServerNotify notifyWithBlock:](DLWServerNotify *self, SEL a2, id a3)
{
  id v4; // x20
  NSURL *v5; // x21
  void *v6; // x21
  void *v7; // x21
  OS_dispatch_source *v8; // x21
  NSObject *v9; // x21
  dispatch_source_t v10; // x22
  OS_dispatch_source *v11; // x22
  OS_dispatch_source *v12; // x22
  OS_dispatch_source *v13; // x22
  DLWServerNotify *result; // x0
  _QWORD v15[4]; // [xsp+8h] [xbp-A8h] BYREF
  id v16; // [xsp+28h] [xbp-88h] BYREF
  _QWORD handler[4]; // [xsp+30h] [xbp-80h] BYREF
  id v18; // [xsp+50h] [xbp-60h] BYREF
  id location; // [xsp+58h] [xbp-58h] BYREF

  v4 = objc_retain(a3);
  if ( !-[DLWServerNotify fileDescriptor](self, "fileDescriptor") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWServerNotify fileURL](self, "fileURL"));
    -[DLWServerNotify setFileDescriptor:](
      self,
      "setFileDescriptor:",
      open(-[NSURL fileSystemRepresentation](objc_retainAutorelease(v5), "fileSystemRepresentation"), 0x8000));
    objc_release(v5);
    v6 = objc_msgSend(
           objc_alloc((Class)&OBJC_CLASS___NSFileHandle),
           "initWithFileDescriptor:closeOnDealloc:",
           -[DLWServerNotify fileDescriptor](self, "fileDescriptor"),
           0);
    -[DLWServerNotify setFileHandle:](self, "setFileHandle:", v6);
    objc_release(v6);
  }
  v7 = objc_msgSend(v4, "copy");
  -[DLWServerNotify setNotifyBlock:](self, "setNotifyBlock:", v7);
  objc_release(v7);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWServerNotify source](self, "source"));
  objc_release(v8);
  if ( !v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(0, 0));
    v10 = dispatch_source_create(
            (dispatch_source_type_t)&_dispatch_source_type_vnode,
            -[DLWServerNotify fileDescriptor](self, "fileDescriptor"),
            2u,
            v9);
    -[DLWServerNotify setSource:](self, "setSource:", v10);
    objc_release(v10);
    objc_initWeak(&location, self);
    v11 = objc_retainAutoreleasedReturnValue(-[DLWServerNotify source](self, "source"));
    handler[0] = _NSConcreteStackBlock;
    handler[1] = 3254779904LL;
    handler[2] = sub_100100388;
    handler[3] = &unk_100718478;
    objc_copyWeak(&v18, &location);
    dispatch_source_set_event_handler((dispatch_source_t)v11, handler);
    objc_release(v11);
    v12 = objc_retainAutoreleasedReturnValue(-[DLWServerNotify source](self, "source"));
    v15[0] = _NSConcreteStackBlock;
    v15[1] = 3254779904LL;
    v15[2] = sub_1001003C8;
    v15[3] = &unk_100718478;
    objc_copyWeak(&v16, &location);
    dispatch_source_set_cancel_handler((dispatch_source_t)v12, v15);
    objc_release(v12);
    v13 = objc_retainAutoreleasedReturnValue(-[DLWServerNotify source](self, "source"));
    dispatch_resume((dispatch_object_t)v13);
    objc_release(v13);
    objc_destroyWeak(&v16);
    objc_destroyWeak(&v18);
    objc_destroyWeak(&location);
    objc_release(v9);
  }
  -[DLWServerNotify notifyIfNeeded](self, "notifyIfNeeded");
  objc_release(v4);
  return result;
}
