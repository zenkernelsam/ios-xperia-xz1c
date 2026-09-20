// -[DLWHTTPRewriteManager lookupWithUrlString:] @ 0x1001d8640
id __cdecl -[DLWHTTPRewriteManager lookupWithUrlString:](DLWHTTPRewriteManager *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableArray *v5; // x20
  void *v6; // x0
  void *v7; // x22
  void *v8; // x21
  __int64 v9; // x24
  void *i; // x26
  void *v11; // x23
  __int64 v12; // x1
  __int128 v14; // [xsp+0h] [xbp-120h] BYREF
  __int128 v15; // [xsp+10h] [xbp-110h]
  __int128 v16; // [xsp+20h] [xbp-100h]
  __int128 v17; // [xsp+30h] [xbp-F0h]
  _BYTE v18[128]; // [xsp+48h] [xbp-D8h] BYREF

  v4 = objc_retain(a3);
  if ( -[NSMutableArray count](self->_parsedRules, "count") )
  {
    v16 = 0u;
    v17 = 0u;
    v14 = 0u;
    v15 = 0u;
    v5 = objc_retain(self->_parsedRules);
    v6 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
           v5,
           "countByEnumeratingWithState:objects:count:",
           &v14,
           v18,
           16);
    if ( v6 )
    {
      v7 = v6;
      v8 = 0;
      v9 = *(_QWORD *)v15;
      do
      {
        for ( i = 0; i != v7; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v15 != v9 )
            objc_enumerationMutation(v5);
          v11 = *(void **)(*((_QWORD *)&v14 + 1) + 8LL * (_QWORD)i);
          if ( (unsigned int)objc_msgSend(v11, "match:", v4, (_QWORD)v14) )
          {
            if ( !v8 )
              v8 = (void *)objc_opt_new(&OBJC_CLASS___DLWHTTPRewriteSet, v12);
            objc_msgSend(v8, "addRule:", v11);
          }
        }
        v7 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
               v5,
               "countByEnumeratingWithState:objects:count:",
               &v14,
               v18,
               16);
      }
      while ( v7 );
    }
    else
    {
      v8 = 0;
    }
    objc_release(v5);
  }
  else
  {
    v8 = 0;
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v8);
}
