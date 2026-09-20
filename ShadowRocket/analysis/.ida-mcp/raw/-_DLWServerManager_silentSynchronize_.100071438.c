// -[DLWServerManager silentSynchronize] @ 0x100071438
void __cdecl -[DLWServerManager silentSynchronize](DLWServerManager *self, SEL a2)
{
  NSObject *v2; // x19
  _QWORD v3[4]; // [xsp+0h] [xbp-40h] BYREF
  id v4; // [xsp+20h] [xbp-20h] BYREF
  id location; // [xsp+28h] [xbp-18h] BYREF

  objc_initWeak(&location, self);
  v2 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(0, 0));
  v3[0] = _NSConcreteStackBlock;
  v3[1] = 3254779904LL;
  v3[2] = sub_1000714DC;
  v3[3] = &unk_100718478;
  objc_copyWeak(&v4, &location);
  dispatch_async(v2, v3);
  objc_release(v2);
  objc_destroyWeak(&v4);
  objc_destroyWeak(&location);
}
