// -[GCDLinkedMap removeKeysAndObjectsUsingBlock:] @ 0x10022f0fc
void __cdecl -[GCDLinkedMap removeKeysAndObjectsUsingBlock:](GCDLinkedMap *self, SEL a2, id a3)
{
  unsigned int (__fastcall **v4)(id, id, id, _BYTE *); // x19
  _GCDLinkedMapNode *v5; // x0
  _GCDLinkedMapNode *v6; // x21
  _GCDLinkedMapNode *v7; // x22
  char v8; // [xsp+Fh] [xbp-21h] BYREF

  v4 = (unsigned int (__fastcall **)(id, id, id, _BYTE *))objc_retain(a3);
  if ( v4 )
  {
    v5 = objc_retain(self->_map->_head);
    v8 = 0;
    if ( v5 )
    {
      v6 = v5;
      do
      {
        v7 = objc_retain(v6->_next);
        if ( v4[2](v4, v6->_key, v6->_value, &v8) )
        {
          -[_GCDLinkedMap removeNode:](self->_map, "removeNode:", v6);
          ++self->_mutations;
        }
        objc_release(v6);
        if ( !v7 )
          break;
        v6 = v7;
      }
      while ( (v8 & 1) == 0 );
      objc_release(v7);
    }
  }
  objc_release(v4);
}
