// -[GCDLRUCache _trimToAge:] @ 0x10022faf8
void __cdecl -[GCDLRUCache _trimToAge:](GCDLRUCache *self, SEL a2, double a3)
{
  double Current; // d9
  _GCDLinkedMapNode *tail; // x8
  NSMutableArray *v7; // x20
  int v8; // w22
  _GCDLinkedMap *lru; // x0
  _GCDLinkedMapNode *v10; // x8
  id v11; // x21
  char v12; // w27
  NSMutableArray *v13; // x22
  NSObject *v14; // x21
  NSMutableArray *v15; // x22
  NSObject *v16; // x19
  _QWORD v17[4]; // [xsp+0h] [xbp-C0h] BYREF
  id v18; // [xsp+20h] [xbp-A0h]
  _QWORD block[4]; // [xsp+28h] [xbp-98h] BYREF
  id v20; // [xsp+48h] [xbp-78h]

  Current = CFAbsoluteTimeGetCurrent();
  os_unfair_lock_lock(&self->_lock);
  if ( a3 <= 0.0 )
  {
    -[_GCDLinkedMap removeAll](self->_lru, "removeAll");
LABEL_23:
    os_unfair_lock_unlock(&self->_lock);
    return;
  }
  if ( a3 == 1.79769313e308 )
    goto LABEL_23;
  tail = self->_lru->_tail;
  if ( !tail || Current - tail->_time <= a3 )
    goto LABEL_23;
  os_unfair_lock_unlock(&self->_lock);
  v7 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithCapacity:](&OBJC_CLASS___NSMutableArray, "arrayWithCapacity:", 16));
  do
  {
    while ( !os_unfair_lock_trylock(&self->_lock) )
      usleep(0x4E20u);
    v8 = 16;
    while ( 1 )
    {
      lru = self->_lru;
      v10 = lru->_tail;
      if ( !v10 || Current - v10->_time <= a3 )
        break;
      v11 = objc_retainAutoreleasedReturnValue(-[_GCDLinkedMap removeTailNode](lru, "removeTailNode"));
      if ( v11 )
        -[NSMutableArray addObject:](v7, "addObject:", v11);
      objc_release(v11);
      if ( !--v8 )
      {
        v12 = 0;
        goto LABEL_16;
      }
    }
    v12 = 1;
LABEL_16:
    if ( (unsigned __int64)-[NSMutableArray count](v7, "count") >= 0x10 )
    {
      v13 = objc_retain(v7);
      v7 = (NSMutableArray *)objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSMutableArray), "initWithCapacity:", 16);
      objc_release(v13);
      v14 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(-2, 0));
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_10022FD68;
      block[3] = &unk_100718448;
      v20 = v13;
      v15 = objc_retain(v13);
      dispatch_async(v14, block);
      objc_release(v14);
      objc_release(v20);
      objc_release(v15);
    }
    os_unfair_lock_unlock(&self->_lock);
  }
  while ( (v12 & 1) == 0 );
  if ( -[NSMutableArray count](v7, "count") )
  {
    v16 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(-2, 0));
    v17[0] = _NSConcreteStackBlock;
    v17[1] = 3254779904LL;
    v17[2] = sub_10022FD70;
    v17[3] = &unk_100718448;
    v18 = objc_retain(v7);
    dispatch_async(v16, v17);
    objc_release(v16);
    objc_release(v18);
  }
  objc_release(v7);
}
