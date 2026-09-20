// -[GCDLRUCache setObject:forKey:] @ 0x10022f804
void __cdecl -[GCDLRUCache setObject:forKey:](GCDLRUCache *self, SEL a2, id a3, id a4)
{
  id v7; // x19
  id v8; // x20
  _GCDLinkedMapNode *v9; // x22
  double Current; // d0
  double v11; // d8
  _GCDLinkedMap *lru; // x0
  id v13; // x23
  NSObject *v14; // x24
  id v15; // x23
  _QWORD block[4]; // [xsp+8h] [xbp-68h] BYREF
  id v17; // [xsp+28h] [xbp-48h]

  v7 = objc_retain(a3);
  v8 = objc_retain(a4);
  if ( v8 )
  {
    if ( v7 )
    {
      os_unfair_lock_lock(&self->_lock);
      v9 = objc_retainAutoreleasedReturnValue((id)CFDictionaryGetValue(self->_lru->_dic, v8));
      Current = CFAbsoluteTimeGetCurrent();
      v11 = Current;
      if ( v9 )
      {
        v9->_time = Current;
        objc_storeStrong(&v9->_value, a3);
        -[_GCDLinkedMap bringNodeToHead:](self->_lru, "bringNodeToHead:", v9);
      }
      else
      {
        v9 = +[_GCDLinkedMapNode new](&OBJC_CLASS____GCDLinkedMapNode, "new");
        v9->_time = v11;
        objc_storeStrong(&v9->_key, a4);
        objc_storeStrong(&v9->_value, a3);
        -[_GCDLinkedMap insertNodeAtHead:](self->_lru, "insertNodeAtHead:", v9);
      }
      lru = self->_lru;
      if ( lru->_totalCount > self->_countLimit )
      {
        v13 = objc_retainAutoreleasedReturnValue(-[_GCDLinkedMap removeTailNode](lru, "removeTailNode"));
        v14 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(-2, 0));
        block[0] = _NSConcreteStackBlock;
        block[1] = 3254779904LL;
        block[2] = sub_10022F9BC;
        block[3] = &unk_100718448;
        v17 = v13;
        v15 = objc_retain(v13);
        dispatch_async(v14, block);
        objc_release(v14);
        objc_release(v17);
        objc_release(v15);
      }
      os_unfair_lock_unlock(&self->_lock);
      objc_release(v9);
    }
    else
    {
      -[GCDLRUCache removeObjectForKey:](self, "removeObjectForKey:", v8);
    }
  }
  objc_release(v8);
  objc_release(v7);
}
