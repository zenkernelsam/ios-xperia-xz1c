// -[GCDLinkedMap enumerateKeysAndObjectsUsingBlock:] @ 0x10022f1b4
void __cdecl -[GCDLinkedMap enumerateKeysAndObjectsUsingBlock:](GCDLinkedMap *self, SEL a2, id a3)
{
  void (__fastcall **v4)(id, id, id, _BYTE *); // x19
  unsigned __int64 mutations; // x23
  _GCDLinkedMapNode *v6; // x0
  _GCDLinkedMapNode *v7; // x21
  _GCDLinkedMapNode *v8; // x22
  char v9; // [xsp+Fh] [xbp-31h] BYREF

  v4 = (void (__fastcall **)(id, id, id, _BYTE *))objc_retain(a3);
  mutations = self->_mutations;
  v9 = 0;
  v6 = objc_retain(self->_map->_head);
  if ( v6 )
  {
    v7 = v6;
    do
    {
      v4[2](v4, v7->_key, v7->_value, &v9);
      if ( mutations != self->_mutations )
        objc_exception_throw(
          objc_autorelease(
            objc_retainAutoreleasedReturnValue(
              +[NSException exceptionWithName:reason:userInfo:](
                &OBJC_CLASS___NSException,
                "exceptionWithName:reason:userInfo:",
                NSGenericException,
                CFSTR("Collection was mutated during enumeration"),
                0))));
      v8 = objc_retain(v7->_next);
      objc_release(v7);
      if ( !v8 )
        break;
      v7 = v8;
    }
    while ( (v9 & 1) == 0 );
    objc_release(v8);
  }
  objc_release(v4);
}
