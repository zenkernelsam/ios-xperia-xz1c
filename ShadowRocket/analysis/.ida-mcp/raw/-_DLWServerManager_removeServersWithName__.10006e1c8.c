// -[DLWServerManager removeServersWithName:] @ 0x10006e1c8
void __cdecl -[DLWServerManager removeServersWithName:](DLWServerManager *self, SEL a2, id a3)
{
  id v4; // x19
  DLWSentinel *v5; // x21
  __int64 v6; // x1
  void *v7; // x21
  NSMutableArray *v8; // x22
  id v9; // x21
  void **v10; // [xsp+0h] [xbp-50h] BYREF
  __int64 v11; // [xsp+8h] [xbp-48h]
  __int64 (__fastcall *v12)(int, id); // [xsp+10h] [xbp-40h]
  void *v13; // [xsp+18h] [xbp-38h]
  id v14; // [xsp+20h] [xbp-30h]
  id v15; // [xsp+28h] [xbp-28h]

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") )
  {
    os_unfair_lock_lock(&self->_lock);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWServerManager sentinel](self, "sentinel"));
    -[DLWSentinel increase](v5, "increase");
    objc_release(v5);
    v7 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableIndexSet, v6);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
    v10 = _NSConcreteStackBlock;
    v11 = 3254779904LL;
    v12 = sub_10006E2EC;
    v13 = &unk_100719E98;
    v14 = objc_retain(v4);
    v9 = objc_retain(v7);
    v15 = v9;
    -[NSMutableArray enumerateObjectsUsingBlock:](v8, "enumerateObjectsUsingBlock:", &v10);
    objc_release(v8);
    if ( objc_msgSend(v9, "count", v10, v11, v12, v13) )
      -[DLWServerManager _removeServersAtIndexes:](self, "_removeServersAtIndexes:", v9);
    os_unfair_lock_unlock(&self->_lock);
    objc_release(v15);
    objc_release(v14);
    objc_release(v9);
  }
  objc_release(v4);
}
