// -[DLWServerManager _asyncReadAllServers] @ 0x10006d36c
void __cdecl -[DLWServerManager _asyncReadAllServers](DLWServerManager *self, SEL a2)
{
  DLWSentinel *v3; // x20
  unsigned int v4; // w21
  NSMutableArray *v5; // x20
  void *v6; // x22
  id v7; // x20
  NSObject *v8; // x19
  id v9; // x20
  id v10; // x21
  _QWORD block[4]; // [xsp+8h] [xbp-78h] BYREF
  id v12; // [xsp+28h] [xbp-58h]
  id v13; // [xsp+30h] [xbp-50h]
  id v14; // [xsp+38h] [xbp-48h] BYREF
  unsigned int v15; // [xsp+40h] [xbp-40h]
  id location; // [xsp+48h] [xbp-38h] BYREF

  os_unfair_lock_lock(&self->_lock);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWServerManager sentinel](self, "sentinel"));
  v4 = -[DLWSentinel increase](v3, "increase");
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
  v6 = -[NSMutableArray mutableCopy](v5, "mutableCopy");
  objc_release(v5);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServerManager _lookupCurrent](self, "_lookupCurrent"));
  os_unfair_lock_unlock(&self->_lock);
  objc_initWeak(&location, self);
  v8 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(0, 0));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_10006D4D0;
  block[3] = &unk_100719E38;
  objc_copyWeak(&v14, &location);
  v15 = v4;
  v12 = v6;
  v13 = v7;
  v9 = objc_retain(v7);
  v10 = objc_retain(v6);
  dispatch_async(v8, block);
  objc_release(v8);
  objc_release(v13);
  objc_release(v12);
  objc_release(v9);
  objc_release(v10);
  objc_destroyWeak(&v14);
  objc_destroyWeak(&location);
}
