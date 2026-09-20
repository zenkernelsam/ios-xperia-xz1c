// -[GCDExpiringKeySet containsKey:] @ 0x10022e638
bool __cdecl -[GCDExpiringKeySet containsKey:](GCDExpiringKeySet *self, SEL a2, id a3)
{
  id v4; // x19
  double *v5; // x20
  double Current; // d0
  bool v7; // w21

  v4 = objc_retain(a3);
  if ( v4 && self->_ttl > 0.0 )
  {
    v5 = objc_retainAutoreleasedReturnValue((id)CFDictionaryGetValue(self->_map->_dic, v4));
    if ( v5 )
    {
      Current = CFAbsoluteTimeGetCurrent();
      if ( Current - v5[5] <= self->_ttl )
      {
        v5[5] = Current;
        -[_GCDLinkedMap bringNodeToHead:](self->_map, "bringNodeToHead:", v5);
        v7 = 1;
LABEL_9:
        objc_release(v5);
        goto LABEL_10;
      }
      -[_GCDLinkedMap removeNode:](self->_map, "removeNode:", v5);
    }
    v7 = 0;
    goto LABEL_9;
  }
  v7 = 0;
LABEL_10:
  objc_release(v4);
  return v7;
}
