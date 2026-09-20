// -[DLWServerManager _notifyResourcePath] @ 0x100071e98
void __cdecl -[DLWServerManager _notifyResourcePath](DLWServerManager *self, SEL a2)
{
  NSString *v3; // x20
  NSObject *v4; // x20
  NSObject *v5; // x21
  void **v6; // [xsp+0h] [xbp-50h] BYREF
  __int64 v7; // [xsp+8h] [xbp-48h]
  __int64 (__fastcall *v8)(); // [xsp+10h] [xbp-40h]
  void *v9; // [xsp+18h] [xbp-38h]
  id v10; // [xsp+20h] [xbp-30h] BYREF
  id location; // [xsp+28h] [xbp-28h] BYREF

  objc_initWeak(&location, self);
  -[DLWServerManager _sourceCancelHandler](self, "_sourceCancelHandler");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWServerManager statePath](self, "statePath"));
  -[DLWServerManager setFileDescriptor:](
    self,
    "setFileDescriptor:",
    open(-[NSString fileSystemRepresentation](objc_retainAutorelease(v3), "fileSystemRepresentation"), 0x8000));
  objc_release(v3);
  v4 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(0, 0));
  v5 = dispatch_source_create(
         (dispatch_source_type_t)&_dispatch_source_type_vnode,
         -[DLWServerManager fileDescriptor](self, "fileDescriptor"),
         8u,
         v4);
  v6 = _NSConcreteStackBlock;
  v7 = 3254779904LL;
  v8 = sub_100071FF0;
  v9 = &unk_100718478;
  objc_copyWeak(&v10, &location);
  dispatch_source_set_event_handler(v5, &v6);
  -[DLWServerManager setSource:](self, "setSource:", v5, v6, v7, v8, v9);
  dispatch_resume(v5);
  objc_destroyWeak(&v10);
  objc_release(v5);
  objc_release(v4);
  objc_destroyWeak(&location);
}
