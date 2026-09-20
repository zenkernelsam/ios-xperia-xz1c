// -[DLWHTTP2ProxyMessage generateHeaders] @ 0x1000f51fc
void __cdecl -[DLWHTTP2ProxyMessage generateHeaders](DLWHTTP2ProxyMessage *self, SEL a2)
{
  NSMutableArray *v3; // x20
  void *v4; // x0
  void *v5; // x22
  __int64 v6; // x25
  void *i; // x23
  void *v8; // x28
  void *v9; // x26
  unsigned __int8 v10; // w27
  void *v11; // x27
  void *v12; // x26
  void *v13; // x27
  unsigned int v14; // w24
  void *v15; // x0
  void *v16; // x28
  void *v17; // x0
  id v18; // x24
  __int128 v19; // [xsp+10h] [xbp-120h] BYREF
  __int128 v20; // [xsp+20h] [xbp-110h]
  __int128 v21; // [xsp+30h] [xbp-100h]
  __int128 v22; // [xsp+40h] [xbp-F0h]
  _BYTE v23[128]; // [xsp+50h] [xbp-E0h] BYREF

  if ( -[NSMutableArray count](self->_rawHeaders, "count")
    && !-[NSMutableDictionary count](self->_headers, "count")
    && !self->_headersFromRaw )
  {
    v21 = 0u;
    v22 = 0u;
    v19 = 0u;
    v20 = 0u;
    v3 = objc_retain(self->_rawHeaders);
    v4 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
           v3,
           "countByEnumeratingWithState:objects:count:",
           &v19,
           v23,
           16);
    if ( v4 )
    {
      v5 = v4;
      v6 = *(_QWORD *)v20;
      do
      {
        for ( i = 0; i != v5; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v20 != v6 )
            objc_enumerationMutation(v3);
          v8 = *(void **)(*((_QWORD *)&v19 + 1) + 8LL * (_QWORD)i);
          v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "name"));
          v10 = (unsigned __int8)objc_msgSend(v9, "hasPrefix:", CFSTR(":"));
          objc_release(v9);
          if ( (v10 & 1) == 0 )
          {
            v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "name"));
            v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "lowercaseString"));
            objc_release(v11);
            v13 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](self->_headers, "objectForKeyedSubscript:", v12));
            if ( v13 )
            {
              v14 = (unsigned int)objc_msgSend(v12, "isEqualToString:", CFSTR("cookie"));
              v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "value"));
              v16 = v15;
              if ( v14 )
                v17 = objc_msgSend(v13, "stringByAppendingFormat:", CFSTR("; %@"), v15);
              else
                v17 = objc_msgSend(v13, "stringByAppendingFormat:", CFSTR(", %@"), v15);
              v18 = objc_retainAutoreleasedReturnValue(v17);
              -[NSMutableDictionary setObject:forKeyedSubscript:](
                self->_headers,
                "setObject:forKeyedSubscript:",
                v18,
                v12);
              objc_release(v18);
            }
            else
            {
              v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "value"));
              -[NSMutableDictionary setObject:forKeyedSubscript:](
                self->_headers,
                "setObject:forKeyedSubscript:",
                v16,
                v12);
            }
            objc_release(v16);
            objc_release(v13);
            objc_release(v12);
          }
        }
        v5 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
               v3,
               "countByEnumeratingWithState:objects:count:",
               &v19,
               v23,
               16);
      }
      while ( v5 );
    }
    objc_release(v3);
    self->_headersFromRaw = 1;
  }
}
