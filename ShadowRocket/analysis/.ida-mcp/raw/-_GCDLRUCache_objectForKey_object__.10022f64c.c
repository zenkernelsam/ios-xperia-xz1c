// -[GCDLRUCache objectForKey:object:] @ 0x10022f64c
id __cdecl -[GCDLRUCache objectForKey:object:](GCDLRUCache *self, SEL a2, id a3, id a4)
{
  id v7; // x19
  id v8; // x0
  void *v9; // x20
  CFAbsoluteTime *v10; // x0
  _GCDLinkedMapNode *v11; // x22
  id v12; // x21
  _GCDLinkedMap *lru; // x0
  id v14; // x23
  NSObject *v15; // x24
  id v16; // x23
  _QWORD block[4]; // [xsp+8h] [xbp-58h] BYREF
  id v19; // [xsp+28h] [xbp-38h]

  v7 = objc_retain(a3);
  v8 = objc_retain(a4);
  v9 = v8;
  if ( v7 )
  {
    os_unfair_lock_lock(&self->_lock);
    v10 = objc_retainAutoreleasedReturnValue((id)CFDictionaryGetValue(self->_lru->_dic, v7));
    if ( v10 )
    {
      v11 = (_GCDLinkedMapNode *)v10;
      v10[5] = CFAbsoluteTimeGetCurrent();
      -[_GCDLinkedMap bringNodeToHead:](self->_lru, "bringNodeToHead:", v11);
    }
    else
    {
      v11 = +[_GCDLinkedMapNode new](&OBJC_CLASS____GCDLinkedMapNode, "new");
      v11->_time = CFAbsoluteTimeGetCurrent();
      objc_storeStrong(&v11->_key, a3);
      objc_storeStrong(&v11->_value, a4);
      -[_GCDLinkedMap insertNodeAtHead:](self->_lru, "insertNodeAtHead:", v11);
      lru = self->_lru;
      if ( lru->_totalCount > self->_countLimit )
      {
        v14 = objc_retainAutoreleasedReturnValue(-[_GCDLinkedMap removeTailNode](lru, "removeTailNode"));
        v15 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(-2, 0));
        block[0] = _NSConcreteStackBlock;
        block[1] = 3254779904LL;
        block[2] = sub_10022F7FC;
        block[3] = &unk_100718448;
        v19 = v14;
        v16 = objc_retain(v14);
        dispatch_async(v15, block);
        objc_release(v15);
        objc_release(v19);
        objc_release(v16);
      }
    }
    os_unfair_lock_unlock(&self->_lock);
    v12 = objc_retain(v11->_value);
    objc_release(v11);
  }
  else
  {
    v12 = objc_retain(v8);
  }
  objc_release(v9);
  objc_release(v7);
  return objc_autoreleaseReturnValue(v12);
}
