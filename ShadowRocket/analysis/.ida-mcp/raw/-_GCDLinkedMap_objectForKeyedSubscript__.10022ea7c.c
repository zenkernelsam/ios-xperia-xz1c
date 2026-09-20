// -[GCDLinkedMap objectForKeyedSubscript:] @ 0x10022ea7c
id __cdecl -[GCDLinkedMap objectForKeyedSubscript:](GCDLinkedMap *self, SEL a2, id a3)
{
  CFAbsoluteTime *v4; // x0
  CFAbsoluteTime *v5; // x19
  CFAbsoluteTime *v6; // x20

  if ( a3 )
  {
    v4 = objc_retainAutoreleasedReturnValue((id)CFDictionaryGetValue(self->_map->_dic, a3));
    v5 = v4;
    if ( v4 )
    {
      v4[5] = CFAbsoluteTimeGetCurrent();
      if ( self->_countLimit )
      {
        -[_GCDLinkedMap bringNodeToHead:](self->_map, "bringNodeToHead:", v5);
        ++self->_mutations;
      }
      v4 = (CFAbsoluteTime *)*((_QWORD *)v5 + 4);
    }
    v6 = objc_retain(v4);
    objc_release(v5);
  }
  else
  {
    v6 = 0;
  }
  return objc_autoreleaseReturnValue(v6);
}
