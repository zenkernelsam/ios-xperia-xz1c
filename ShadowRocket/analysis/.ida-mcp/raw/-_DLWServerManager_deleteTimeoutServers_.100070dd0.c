// -[DLWServerManager deleteTimeoutServers] @ 0x100070dd0
void __cdecl -[DLWServerManager deleteTimeoutServers](DLWServerManager *self, SEL a2)
{
  DLWSentinel *v3; // x20
  __int64 v4; // x1
  void *v5; // x20
  NSMutableArray *v6; // x21
  id v7; // x20
  _QWORD v8[4]; // [xsp+8h] [xbp-48h] BYREF
  id v9; // [xsp+28h] [xbp-28h]

  os_unfair_lock_lock(&self->_lock);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWServerManager sentinel](self, "sentinel"));
  -[DLWSentinel increase](v3, "increase");
  objc_release(v3);
  v5 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableIndexSet, v4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
  v8[0] = _NSConcreteStackBlock;
  v8[1] = 3254779904LL;
  v8[2] = sub_100070EC4;
  v8[3] = &unk_100719E68;
  v7 = objc_retain(v5);
  v9 = v7;
  -[NSMutableArray enumerateObjectsUsingBlock:](v6, "enumerateObjectsUsingBlock:", v8);
  objc_release(v6);
  if ( objc_msgSend(v7, "count") )
    -[DLWServerManager _removeServersAtIndexes:](self, "_removeServersAtIndexes:", v7);
  os_unfair_lock_unlock(&self->_lock);
  objc_release(v9);
  objc_release(v7);
}
