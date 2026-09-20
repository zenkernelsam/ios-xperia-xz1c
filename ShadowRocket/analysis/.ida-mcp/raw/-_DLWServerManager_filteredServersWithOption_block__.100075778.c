// -[DLWServerManager filteredServersWithOption:block:] @ 0x100075778
id __cdecl -[DLWServerManager filteredServersWithOption:block:](
        DLWServerManager *self,
        SEL a2,
        unsigned __int64 a3,
        id a4)
{
  char v4; // w21
  id v6; // x19
  __int64 v7; // x1
  __int64 v8; // x1
  void *v9; // x20
  void *v10; // x22
  NSMutableArray *v11; // x24
  id v12; // x19
  id v13; // x20
  id v14; // x22
  NSUserDefaults *v15; // x21
  unsigned int v16; // w23
  void *v17; // x21
  id v18; // x0
  _QWORD v20[4]; // [xsp+8h] [xbp-68h] BYREF
  id v21; // [xsp+28h] [xbp-48h]
  id v22; // [xsp+30h] [xbp-40h]
  id v23; // [xsp+38h] [xbp-38h]

  v4 = a3;
  v6 = objc_retain(a4);
  v9 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v7);
  if ( (v4 & 1) != 0 )
    v10 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableIndexSet, v8);
  else
    v10 = 0;
  os_unfair_lock_lock(&self->_lock);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
  v20[0] = _NSConcreteStackBlock;
  v20[1] = 3254779904LL;
  v20[2] = sub_10007592C;
  v20[3] = &unk_100719F68;
  v12 = objc_retain(v6);
  v23 = v12;
  v13 = objc_retain(v9);
  v21 = v13;
  v14 = objc_retain(v10);
  v22 = v14;
  -[NSMutableArray enumerateObjectsUsingBlock:](v11, "enumerateObjectsUsingBlock:", v20);
  objc_release(v11);
  if ( v14 && objc_msgSend(v14, "count") )
    -[DLWServerManager _removeServersAtIndexes:](self, "_removeServersAtIndexes:", v14);
  os_unfair_lock_unlock(&self->_lock);
  if ( (v4 & 2) != 0 && objc_msgSend(v13, "count") )
  {
    v15 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults standardUserDefaults](&OBJC_CLASS___NSUserDefaults, "standardUserDefaults"));
    v16 = -[NSUserDefaults boolForKey:](v15, "boolForKey:", CFSTR("DLWSubscribeSortByPingKey"));
    objc_release(v15);
    if ( v16 )
      objc_msgSend(v13, "serversSortByPing");
    else
      objc_msgSend(v13, "serversSortByWeight");
  }
  v17 = v22;
  v18 = objc_retainAutoreleaseReturnValue(v13);
  objc_release(v17);
  objc_release(v21);
  objc_release(v23);
  objc_release(v13);
  objc_release(v14);
  objc_release(v12);
  return v13;
}
