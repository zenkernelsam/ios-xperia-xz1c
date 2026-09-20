// -[NSMutableArray removeObjectsUsingBlock:] @ 0x10022df84
void __cdecl -[NSMutableArray removeObjectsUsingBlock:](NSMutableArray *self, SEL a2, id a3)
{
  __int64 (__fastcall **v4)(id, void *, __int64, _BYTE *); // x19
  void *v5; // x21
  unsigned __int64 v6; // x25
  void *v7; // x23
  int v8; // w24
  char v9; // [xsp+Fh] [xbp-41h] BYREF

  v4 = (__int64 (__fastcall **)(id, void *, __int64, _BYTE *))objc_retain(a3);
  if ( v4 && -[NSMutableArray count](self, "count") )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[NSMutableIndexSet indexSet](&OBJC_CLASS___NSMutableIndexSet, "indexSet"));
    v9 = 0;
    if ( -[NSMutableArray count](self, "count") )
    {
      v6 = 1;
      do
      {
        v7 = objc_retainAutoreleasedReturnValue(-[NSMutableArray objectAtIndexedSubscript:](self, "objectAtIndexedSubscript:", v6 - 1));
        v8 = v4[2](v4, v7, v6 - 1, &v9);
        objc_release(v7);
        if ( v8 )
          objc_msgSend(v5, "addIndex:", v6 - 1);
        if ( v6 >= (unsigned __int64)-[NSMutableArray count](self, "count") )
          break;
        ++v6;
      }
      while ( (v9 & 1) == 0 );
    }
    if ( objc_msgSend(v5, "count") )
      -[NSMutableArray removeObjectsAtIndexes:](self, "removeObjectsAtIndexes:", v5);
    objc_release(v5);
  }
  objc_release(v4);
}
