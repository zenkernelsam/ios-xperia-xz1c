// -[GCDLinkedMap bringKeyToHead:] @ 0x10022ed64
void __cdecl -[GCDLinkedMap bringKeyToHead:](GCDLinkedMap *self, SEL a2, id a3)
{
  CFAbsoluteTime *v4; // x20

  if ( a3 )
  {
    v4 = objc_retainAutoreleasedReturnValue((id)CFDictionaryGetValue(self->_map->_dic, a3));
    if ( v4 )
    {
      v4[5] = CFAbsoluteTimeGetCurrent();
      -[_GCDLinkedMap bringNodeToHead:](self->_map, "bringNodeToHead:", v4);
      ++self->_mutations;
    }
    objc_release(v4);
  }
}
