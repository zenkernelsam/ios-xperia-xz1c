// -[DLWServerManager removeServersWithIds:] @ 0x100070750
void __cdecl -[DLWServerManager removeServersWithIds:](DLWServerManager *self, SEL a2, id a3)
{
  id v4; // x20
  DLWSentinel *v5; // x21
  __int64 v6; // x1
  void *v7; // x21
  NSSet *v8; // x22
  __int64 v9; // x1
  void *v10; // x23
  NSMutableArray *v11; // x24
  NSSet *v12; // x20
  id v13; // x21
  id v14; // x22
  NSMutableArray *v15; // x23
  _QWORD v16[4]; // [xsp+8h] [xbp-B8h] BYREF
  id v17; // [xsp+28h] [xbp-98h]
  id v18; // [xsp+30h] [xbp-90h]
  _QWORD v19[4]; // [xsp+38h] [xbp-88h] BYREF
  id v20; // [xsp+58h] [xbp-68h]
  id v21; // [xsp+60h] [xbp-60h]
  id v22; // [xsp+68h] [xbp-58h]

  v4 = objc_retain(a3);
  os_unfair_lock_lock(&self->_lock);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServerManager sentinel](self, "sentinel"));
  -[DLWSentinel increase](v5, "increase");
  objc_release(v5);
  v7 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableIndexSet, v6);
  v8 = objc_retainAutoreleasedReturnValue(+[NSSet setWithArray:](&OBJC_CLASS___NSSet, "setWithArray:", v4));
  objc_release(v4);
  v10 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableSet, v9);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
  v19[0] = _NSConcreteStackBlock;
  v19[1] = 3254779904LL;
  v19[2] = sub_100070954;
  v19[3] = &unk_100719EC8;
  v12 = objc_retain(v8);
  v20 = v12;
  v13 = objc_retain(v7);
  v21 = v13;
  v14 = objc_retain(v10);
  v22 = v14;
  -[NSMutableArray enumerateObjectsUsingBlock:](v11, "enumerateObjectsUsingBlock:", v19);
  objc_release(v11);
  if ( objc_msgSend(v14, "count") )
  {
    v15 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
    v16[0] = _NSConcreteStackBlock;
    v16[1] = 3254779904LL;
    v16[2] = sub_100070A08;
    v16[3] = &unk_100719E98;
    v17 = objc_retain(v14);
    v18 = objc_retain(v13);
    -[NSMutableArray enumerateObjectsUsingBlock:](v15, "enumerateObjectsUsingBlock:", v16);
    objc_release(v15);
    objc_release(v18);
    objc_release(v17);
  }
  if ( objc_msgSend(v13, "count") )
    -[DLWServerManager _removeServersAtIndexes:](self, "_removeServersAtIndexes:", v13);
  os_unfair_lock_unlock(&self->_lock);
  objc_release(v22);
  objc_release(v21);
  objc_release(v20);
  objc_release(v14);
  objc_release(v12);
  objc_release(v13);
}
