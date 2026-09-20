// -[GCDLinkedMap enumerateKeysAndObjectsWithOptions:usingBlock:] @ 0x10022f298
void __cdecl -[GCDLinkedMap enumerateKeysAndObjectsWithOptions:usingBlock:](
        GCDLinkedMap *self,
        SEL a2,
        unsigned __int64 a3,
        id a4)
{
  id v6; // x19
  unsigned __int64 mutations; // x23
  __int64 v8; // x9
  _QWORD *v9; // x0
  _QWORD *v10; // x21
  __int64 v11; // x24
  _QWORD *v12; // x22
  char v13; // [xsp+Fh] [xbp-31h] BYREF

  v6 = objc_retain(a4);
  mutations = self->_mutations;
  v13 = 0;
  v8 = 24;
  if ( a3 == 2 )
    v8 = 32;
  v9 = objc_retain(*(id *)((char *)&self->_map->super.isa + v8));
  if ( v9 )
  {
    v10 = v9;
    if ( a3 == 2 )
      v11 = 1;
    else
      v11 = 2;
    do
    {
      (*((void (__fastcall **)(id, _QWORD, _QWORD, char *))v6 + 2))(v6, v10[3], v10[4], &v13);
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
      v12 = objc_retain((id)v10[v11]);
      objc_release(v10);
      if ( !v12 )
        break;
      v10 = v12;
    }
    while ( (v13 & 1) == 0 );
    objc_release(v12);
  }
  objc_release(v6);
}
