// -[DLWHTTPParserContext applyModificationsToData:] @ 0x10001aa20
void __cdecl -[DLWHTTPParserContext applyModificationsToData:](DLWHTTPParserContext *self, SEL a2, id a3)
{
  id v4; // x19
  _BOOL4 v5; // w27
  NSMutableArray *v6; // x21
  void *v7; // x20
  void *v8; // x0
  void *v9; // x21
  __int64 v10; // x28
  void *i; // x20
  void *v12; // x22
  void *v13; // x25
  __int64 v14; // x1
  void *v15; // x24
  __int64 v16; // x23
  void *v17; // x25
  void *v18; // x26
  void *v19; // x22
  id obj; // [xsp+8h] [xbp-128h]
  __int128 v21; // [xsp+10h] [xbp-120h] BYREF
  __int128 v22; // [xsp+20h] [xbp-110h]
  __int128 v23; // [xsp+30h] [xbp-100h]
  __int128 v24; // [xsp+40h] [xbp-F0h]
  _BYTE v25[128]; // [xsp+50h] [xbp-E0h] BYREF

  v4 = objc_retain(a3);
  if ( self->parser.upgrade )
    v5 = self->parser.method != 5;
  else
    v5 = 0;
  v23 = 0u;
  v24 = 0u;
  v21 = 0u;
  v22 = 0u;
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTPParserContext modifications](self, "modifications"));
  v7 = objc_retainAutoreleasedReturnValue(-[NSMutableArray reverseObjectEnumerator](v6, "reverseObjectEnumerator"));
  objc_release(v6);
  obj = v7;
  v8 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v21, v25, 16);
  if ( v8 )
  {
    v9 = v8;
    v10 = *(_QWORD *)v22;
    do
    {
      for ( i = 0; i != v9; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v22 != v10 )
          objc_enumerationMutation(obj);
        v12 = *(void **)(*((_QWORD *)&v21 + 1) + 8LL * (_QWORD)i);
        if ( !v5
          || ((unsigned int)objc_msgSend(*(id *)(*((_QWORD *)&v21 + 1) + 8LL * (_QWORD)i), "preserveForUpgrade") & 1) == 0 )
        {
          v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "replacementData"));
          objc_release(v13);
          v15 = objc_msgSend(v12, "range");
          v16 = v14;
          if ( v13 )
          {
            v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "replacementData"));
            v18 = objc_msgSend(objc_retainAutorelease(v17), "bytes");
            v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "replacementData"));
            objc_msgSend(v4, "replaceBytesInRange:withBytes:length:", v15, v16, v18, objc_msgSend(v19, "length"));
            objc_release(v19);
            objc_release(v17);
          }
          else
          {
            objc_msgSend(v4, "replaceBytesInRange:withBytes:length:", v15, v14, 0, 0);
          }
        }
      }
      v9 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v21, v25, 16);
    }
    while ( v9 );
  }
  objc_release(obj);
  objc_release(v4);
}
