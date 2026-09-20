// -[GCDLinkedMap removeObjectForKey:] @ 0x10022eea4
void __cdecl -[GCDLinkedMap removeObjectForKey:](GCDLinkedMap *self, SEL a2, id a3)
{
  void *v4; // x20

  if ( a3 )
  {
    v4 = objc_retainAutoreleasedReturnValue((id)CFDictionaryGetValue(self->_map->_dic, a3));
    if ( v4 )
    {
      -[_GCDLinkedMap removeNode:](self->_map, "removeNode:", v4);
      ++self->_mutations;
    }
    objc_release(v4);
  }
}
