// -[GCDLinkedMap setObject:forKey:tail:] @ 0x10022eb9c
void __cdecl -[GCDLinkedMap setObject:forKey:tail:](GCDLinkedMap *self, SEL a2, id a3, id a4, bool a5)
{
  _BOOL4 v5; // w23
  id v9; // x19
  id v10; // x21
  CFAbsoluteTime *v11; // x0
  _GCDLinkedMapNode *v12; // x22
  _GCDLinkedMap *map; // x0
  _GCDLinkedMap *v14; // x0
  unsigned __int64 countLimit; // x8
  _GCDLinkedMap *v16; // x0
  id v17; // x23
  NSObject *v18; // x24
  id v19; // x23
  _QWORD block[4]; // [xsp+8h] [xbp-68h] BYREF
  id v21; // [xsp+28h] [xbp-48h]

  v5 = a5;
  v9 = objc_retain(a3);
  v10 = objc_retain(a4);
  if ( v10 )
  {
    v11 = objc_retainAutoreleasedReturnValue((id)CFDictionaryGetValue(self->_map->_dic, v10));
    if ( v11 )
    {
      v12 = (_GCDLinkedMapNode *)v11;
      v11[5] = CFAbsoluteTimeGetCurrent();
      objc_storeStrong(&v12->_value, a3);
      map = self->_map;
      if ( v5 )
        -[_GCDLinkedMap bringNodeToTail:](map, "bringNodeToTail:", v12);
      else
        -[_GCDLinkedMap bringNodeToHead:](map, "bringNodeToHead:", v12);
    }
    else
    {
      v12 = +[_GCDLinkedMapNode new](&OBJC_CLASS____GCDLinkedMapNode, "new");
      v12->_time = CFAbsoluteTimeGetCurrent();
      objc_storeStrong(&v12->_key, a4);
      objc_storeStrong(&v12->_value, a3);
      v14 = self->_map;
      if ( v5 )
        -[_GCDLinkedMap insertNodeAtTail:](v14, "insertNodeAtTail:", v12);
      else
        -[_GCDLinkedMap insertNodeAtHead:](v14, "insertNodeAtHead:", v12);
      countLimit = self->_countLimit;
      if ( countLimit )
      {
        v16 = self->_map;
        if ( v16->_totalCount > countLimit )
        {
          v17 = objc_retainAutoreleasedReturnValue(-[_GCDLinkedMap removeTailNode](v16, "removeTailNode"));
          v18 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(-2, 0));
          block[0] = _NSConcreteStackBlock;
          block[1] = 3254779904LL;
          block[2] = sub_10022ED5C;
          block[3] = &unk_100718448;
          v21 = v17;
          v19 = objc_retain(v17);
          dispatch_async(v18, block);
          objc_release(v18);
          objc_release(v21);
          objc_release(v19);
        }
      }
    }
    ++self->_mutations;
    objc_release(v12);
  }
  objc_release(v10);
  objc_release(v9);
}
