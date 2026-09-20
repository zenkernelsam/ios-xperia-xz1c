// -[DLWServerManager readWithBlock:] @ 0x100071708
void __cdecl -[DLWServerManager readWithBlock:](DLWServerManager *self, SEL a2, id a3)
{
  id v4; // x20
  NSObject *v5; // x19
  id v6; // x20
  _QWORD block[4]; // [xsp+8h] [xbp-58h] BYREF
  id v8; // [xsp+28h] [xbp-38h]
  id v9; // [xsp+30h] [xbp-30h] BYREF
  id location; // [xsp+38h] [xbp-28h] BYREF

  v4 = objc_retain(a3);
  objc_initWeak(&location, self);
  v5 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(0, 0));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1000717E4;
  block[3] = &unk_100718538;
  objc_copyWeak(&v9, &location);
  v8 = v4;
  v6 = objc_retain(v4);
  dispatch_async(v5, block);
  objc_release(v5);
  objc_release(v8);
  objc_release(v6);
  objc_destroyWeak(&v9);
  objc_destroyWeak(&location);
}
