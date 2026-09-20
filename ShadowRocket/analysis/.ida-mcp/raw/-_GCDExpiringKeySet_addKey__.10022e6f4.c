// -[GCDExpiringKeySet addKey:] @ 0x10022e6f4
void __cdecl -[GCDExpiringKeySet addKey:](GCDExpiringKeySet *self, SEL a2, id a3)
{
  id v5; // x19
  CFAbsoluteTime Current; // d8
  _GCDLinkedMapNode *v7; // x0
  _GCDLinkedMapNode *v8; // x21
  NSNumber *v9; // x0
  id value; // x8
  unsigned __int64 countLimit; // x8
  _GCDLinkedMap *map; // x0
  id v13; // x0

  v5 = objc_retain(a3);
  if ( v5 && self->_ttl > 0.0 )
  {
    Current = CFAbsoluteTimeGetCurrent();
    v7 = objc_retainAutoreleasedReturnValue((id)CFDictionaryGetValue(self->_map->_dic, v5));
    if ( v7 )
    {
      v8 = v7;
      v7->_time = Current;
      -[_GCDLinkedMap bringNodeToHead:](self->_map, "bringNodeToHead:", v7);
    }
    else
    {
      v8 = +[_GCDLinkedMapNode new](&OBJC_CLASS____GCDLinkedMapNode, "new");
      v8->_time = Current;
      objc_storeStrong(&v8->_key, a3);
      v9 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
      value = v8->_value;
      v8->_value = v9;
      objc_release(value);
      -[_GCDLinkedMap insertNodeAtHead:](self->_map, "insertNodeAtHead:", v8);
      countLimit = self->_countLimit;
      if ( countLimit )
      {
        map = self->_map;
        if ( map->_totalCount > countLimit )
          v13 = objc_unsafeClaimAutoreleasedReturnValue(-[_GCDLinkedMap removeTailNode](map, "removeTailNode"));
      }
    }
    objc_release(v8);
  }
  objc_release(v5);
}
