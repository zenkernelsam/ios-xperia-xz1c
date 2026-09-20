// -[GCDLRUCache upsertObjectForKey:block:] @ 0x100230020
void __cdecl -[GCDLRUCache upsertObjectForKey:block:](GCDLRUCache *self, SEL a2, id a3, id a4)
{
  id v7; // x19
  id v8; // x0
  __int64 (__fastcall **v9)(_QWORD, _QWORD); // x21
  CFAbsoluteTime *v10; // x0
  _GCDLinkedMapNode *v11; // x22
  id v12; // x0
  id value; // x8
  void *v14; // x0
  id v15; // x23
  _GCDLinkedMap *lru; // x0
  id v17; // x24
  NSObject *v18; // x25
  id v19; // x24
  _QWORD block[4]; // [xsp+8h] [xbp-68h] BYREF
  id v21; // [xsp+28h] [xbp-48h]

  v7 = objc_retain(a3);
  v8 = objc_retain(a4);
  v9 = (__int64 (__fastcall **)(_QWORD, _QWORD))v8;
  if ( v7 && v8 )
  {
    os_unfair_lock_lock(&self->_lock);
    v10 = objc_retainAutoreleasedReturnValue((id)CFDictionaryGetValue(self->_lru->_dic, v7));
    if ( v10 )
    {
      v11 = (_GCDLinkedMapNode *)v10;
      v10[5] = CFAbsoluteTimeGetCurrent();
      -[_GCDLinkedMap bringNodeToHead:](self->_lru, "bringNodeToHead:", v11);
      v12 = objc_retainAutoreleasedReturnValue((id)((__int64 (__fastcall **)(_QWORD, id))v9)[2](v9, v11->_value));
      value = v11->_value;
      v11->_value = v12;
      v14 = value;
    }
    else
    {
      v15 = objc_retainAutoreleasedReturnValue((id)v9[2](v9, 0));
      if ( v15 )
      {
        v11 = +[_GCDLinkedMapNode new](&OBJC_CLASS____GCDLinkedMapNode, "new");
        v11->_time = CFAbsoluteTimeGetCurrent();
        objc_storeStrong(&v11->_key, a3);
        objc_storeStrong(&v11->_value, v15);
        -[_GCDLinkedMap insertNodeAtHead:](self->_lru, "insertNodeAtHead:", v11);
        lru = self->_lru;
        if ( lru->_totalCount > self->_countLimit )
        {
          v17 = objc_retainAutoreleasedReturnValue(-[_GCDLinkedMap removeTailNode](lru, "removeTailNode"));
          v18 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(-2, 0));
          block[0] = _NSConcreteStackBlock;
          block[1] = 3254779904LL;
          block[2] = sub_100230210;
          block[3] = &unk_100718448;
          v21 = v17;
          v19 = objc_retain(v17);
          dispatch_async(v18, block);
          objc_release(v18);
          objc_release(v21);
          objc_release(v19);
        }
      }
      else
      {
        v11 = 0;
      }
      v14 = v15;
    }
    objc_release(v14);
    os_unfair_lock_unlock(&self->_lock);
    objc_release(v11);
  }
  objc_release(v9);
  objc_release(v7);
}
