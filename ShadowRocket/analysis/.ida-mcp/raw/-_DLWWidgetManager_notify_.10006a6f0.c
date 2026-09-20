// -[DLWWidgetManager notify] @ 0x10006a6f0
void __cdecl -[DLWWidgetManager notify](DLWWidgetManager *self, SEL a2)
{
  id inited; // x0
  __int64 v4; // x1
  id v5; // x19
  void *v6; // x22
  void *v7; // x21
  NSObject *v8; // x22
  NSObject *v9; // x23
  void **v10; // [xsp+0h] [xbp-60h] BYREF
  __int64 v11; // [xsp+8h] [xbp-58h]
  __int64 (__fastcall *v12)(); // [xsp+10h] [xbp-50h]
  void *v13; // [xsp+18h] [xbp-48h]
  id v14; // [xsp+20h] [xbp-40h] BYREF
  id location; // [xsp+28h] [xbp-38h] BYREF

  inited = objc_initWeak(&location, self);
  v5 = objc_retainAutoreleasedReturnValue((id)sub_100161974(inited, v4));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "path"));
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "stringByAppendingPathComponent:", CFSTR("ServerManager")));
  objc_release(v6);
  -[DLWWidgetManager cancel](self, "cancel");
  -[DLWWidgetManager setFileDescriptor:](
    self,
    "setFileDescriptor:",
    open((const char *)objc_msgSend(objc_retainAutorelease(v7), "fileSystemRepresentation"), 0x8000));
  v8 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(0, 0));
  v9 = dispatch_source_create(
         (dispatch_source_type_t)&_dispatch_source_type_vnode,
         -[DLWWidgetManager fileDescriptor](self, "fileDescriptor"),
         9u,
         v8);
  v10 = _NSConcreteStackBlock;
  v11 = 3254779904LL;
  v12 = sub_10006A88C;
  v13 = &unk_100718478;
  objc_copyWeak(&v14, &location);
  dispatch_source_set_event_handler(v9, &v10);
  -[DLWWidgetManager setSource:](self, "setSource:", v9, v10, v11, v12, v13);
  dispatch_resume(v9);
  objc_destroyWeak(&v14);
  objc_release(v9);
  objc_release(v8);
  objc_release(v7);
  objc_release(v5);
  objc_destroyWeak(&location);
}
