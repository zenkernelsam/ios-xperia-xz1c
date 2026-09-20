// -[DLWBodyRewriteAction executeWithString:] @ 0x1001d69c4
id __cdecl -[DLWBodyRewriteAction executeWithString:](DLWBodyRewriteAction *self, SEL a2, id a3)
{
  id v4; // x19
  signed __int64 v5; // x0
  NSMutableArray *v6; // x20
  void *v7; // x0
  void *v8; // x21
  __int64 v9; // x23
  void *v10; // x24
  void *v11; // x22
  id v12; // x20
  __int128 v14; // [xsp+0h] [xbp-110h] BYREF
  __int128 v15; // [xsp+10h] [xbp-100h]
  __int128 v16; // [xsp+20h] [xbp-F0h]
  __int128 v17; // [xsp+30h] [xbp-E0h]
  _BYTE v18[128]; // [xsp+48h] [xbp-C8h] BYREF

  v4 = objc_retain(a3);
  v5 = -[DLWHTTPRewriteAction type](self, "type");
  if ( (unsigned __int64)(v5 - 3) < 2 )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWJQManager processJSONString:](self->_jqManager, "processJSONString:", v4));
    objc_release(v4);
    v4 = v12;
  }
  else if ( (unsigned __int64)(v5 - 1) <= 1 )
  {
    v16 = 0u;
    v17 = 0u;
    v14 = 0u;
    v15 = 0u;
    v6 = objc_retain(self->_replaces);
    v7 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
           v6,
           "countByEnumeratingWithState:objects:count:",
           &v14,
           v18,
           16);
    if ( v7 )
    {
      v8 = v7;
      v9 = *(_QWORD *)v15;
      do
      {
        v10 = 0;
        v11 = v4;
        do
        {
          if ( *(_QWORD *)v15 != v9 )
            objc_enumerationMutation(v6);
          v4 = objc_retainAutoreleasedReturnValue(
                 objc_msgSend(
                   *(id *)(*(_QWORD *)(*((_QWORD *)&v14 + 1) + 8LL * (_QWORD)v10) + 8LL),
                   "stringByReplacingMatchesInString:options:range:withTemplate:",
                   v11,
                   0,
                   0,
                   objc_msgSend(v11, "length", (_QWORD)v14),
                   *(_QWORD *)(*(_QWORD *)(*((_QWORD *)&v14 + 1) + 8LL * (_QWORD)v10) + 16LL)));
          objc_release(v11);
          v10 = (char *)v10 + 1;
          v11 = v4;
        }
        while ( v8 != v10 );
        v8 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
               v6,
               "countByEnumeratingWithState:objects:count:",
               &v14,
               v18,
               16);
      }
      while ( v8 );
    }
    objc_release(v6);
  }
  objc_release(objc_retainAutoreleaseReturnValue(v4));
  return v4;
}
