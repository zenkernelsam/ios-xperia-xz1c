// -[DLWHTTPMessage allHeaderFields] @ 0x10003a2c4
NSDictionary *__cdecl -[DLWHTTPMessage allHeaderFields](DLWHTTPMessage *self, SEL a2)
{
  void *v3; // x19
  void *v4; // x20
  void *v5; // x0
  void *v6; // x21
  __int64 v7; // x24
  void *i; // x25
  void *v9; // x22
  void *v10; // x23
  void *v11; // x22
  void *v12; // x20
  __int128 v14; // [xsp+0h] [xbp-110h] BYREF
  __int128 v15; // [xsp+10h] [xbp-100h]
  __int128 v16; // [xsp+20h] [xbp-F0h]
  __int128 v17; // [xsp+30h] [xbp-E0h]
  _BYTE v18[128]; // [xsp+48h] [xbp-C8h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
  v14 = 0u;
  v15 = 0u;
  v16 = 0u;
  v17 = 0u;
  v4 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectEnumerator](self->_headerFields, "objectEnumerator", 0));
  v5 = objc_msgSend(v4, "countByEnumeratingWithState:objects:count:", &v14, v18, 16);
  if ( v5 )
  {
    v6 = v5;
    v7 = *(_QWORD *)v15;
    do
    {
      for ( i = 0; i != v6; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v15 != v7 )
          objc_enumerationMutation(v4);
        v9 = *(void **)(*((_QWORD *)&v14 + 1) + 8LL * (_QWORD)i);
        v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "combinedValue"));
        v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "name"));
        objc_msgSend(v3, "setValue:forKey:", v10, v11);
        objc_release(v11);
        objc_release(v10);
      }
      v6 = objc_msgSend(v4, "countByEnumeratingWithState:objects:count:", &v14, v18, 16);
    }
    while ( v6 );
  }
  objc_release(v4);
  v12 = objc_msgSend(v3, "copy");
  objc_release(v3);
  return (NSDictionary *)objc_autoreleaseReturnValue(v12);
}
