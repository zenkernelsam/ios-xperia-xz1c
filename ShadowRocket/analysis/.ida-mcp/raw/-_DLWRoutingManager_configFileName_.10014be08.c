// -[DLWRoutingManager configFileName] @ 0x10014be08
id __cdecl -[DLWRoutingManager configFileName](DLWRoutingManager *self, SEL a2)
{
  _QWORD *v3; // x19
  OS_dispatch_queue *v4; // x20
  void *v5; // x21
  void *v6; // x20
  _QWORD v8[6]; // [xsp+0h] [xbp-80h] BYREF
  __int64 v9; // [xsp+30h] [xbp-50h] BYREF
  __int64 *v10; // [xsp+38h] [xbp-48h]
  __int64 v11; // [xsp+40h] [xbp-40h]
  __int64 (__fastcall *v12)(); // [xsp+48h] [xbp-38h]
  __int64 (__fastcall *v13)(); // [xsp+50h] [xbp-30h]
  id v14; // [xsp+58h] [xbp-28h]

  v9 = 0;
  v10 = &v9;
  v11 = 0x3032000000LL;
  v12 = sub_10014BF44;
  v13 = sub_10014BF54;
  v14 = 0;
  v8[0] = _NSConcreteStackBlock;
  v8[1] = 3254779904LL;
  v8[2] = sub_10014BF5C;
  v8[3] = &unk_100718970;
  v8[4] = self;
  v8[5] = &v9;
  v3 = objc_retainBlock(v8);
  if ( dispatch_get_specific(self->IsOnTargetQueueKey) )
  {
    ((void (__fastcall *)(_QWORD *))v3[2])(v3);
  }
  else
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager queue](self, "queue"));
    dispatch_sync((dispatch_queue_t)v4, v3);
    objc_release(v4);
  }
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend((id)v10[5], "lastPathComponent"));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "stringByDeletingPathExtension"));
  objc_release(v5);
  objc_release(v3);
  _Block_object_dispose(&v9, 8);
  objc_release(v14);
  return objc_autoreleaseReturnValue(v6);
}
