// -[GCDLRUCache _trimRecursively] @ 0x10022fd78
void __cdecl -[GCDLRUCache _trimRecursively](GCDLRUCache *self, SEL a2)
{
  dispatch_time_t v3; // x19
  NSObject *v4; // x20
  _QWORD v5[4]; // [xsp+0h] [xbp-50h] BYREF
  id v6; // [xsp+20h] [xbp-30h] BYREF
  id location; // [xsp+28h] [xbp-28h] BYREF

  objc_initWeak(&location, self);
  v3 = dispatch_time(0, (__int64)(self->_autoTrimInterval * 1000000000.0));
  v4 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(-2, 0));
  v5[0] = _NSConcreteStackBlock;
  v5[1] = 3254779904LL;
  v5[2] = sub_10022FE4C;
  v5[3] = &unk_100718478;
  objc_copyWeak(&v6, &location);
  dispatch_after(v3, v4, v5);
  objc_release(v4);
  objc_destroyWeak(&v6);
  objc_destroyWeak(&location);
}
