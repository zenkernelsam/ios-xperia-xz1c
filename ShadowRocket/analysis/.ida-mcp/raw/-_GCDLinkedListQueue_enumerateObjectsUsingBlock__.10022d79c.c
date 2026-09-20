// -[GCDLinkedListQueue enumerateObjectsUsingBlock:] @ 0x10022d79c
void __cdecl -[GCDLinkedListQueue enumerateObjectsUsingBlock:](GCDLinkedListQueue *self, SEL a2, id a3)
{
  void (__fastcall **v4)(id, id, __int64, char *); // x19
  unsigned __int64 mutations; // x24
  GCDLinkedListNode *v6; // x0
  GCDLinkedListNode *v7; // x22
  __int64 v8; // x21
  id v9; // x23
  GCDLinkedListNode *v10; // x23
  char v11; // [xsp+Fh] [xbp-31h] BYREF

  v4 = (void (__fastcall **)(id, id, __int64, char *))objc_retain(a3);
  if ( v4 )
  {
    mutations = self->_mutations;
    v6 = objc_retain(self->_head);
    v11 = 0;
    if ( v6 )
    {
      v7 = v6;
      v8 = 0;
      do
      {
        v9 = objc_retainAutoreleasedReturnValue(-[GCDLinkedListNode value](v7, "value"));
        v4[2](v4, v9, v8, &v11);
        objc_release(v9);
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
        v10 = objc_retainAutoreleasedReturnValue(-[GCDLinkedListNode next](v7, "next"));
        objc_release(v7);
        if ( !v10 )
          break;
        ++v8;
        v7 = v10;
      }
      while ( (v11 & 1) == 0 );
      objc_release(v10);
    }
  }
  objc_release(v4);
}
