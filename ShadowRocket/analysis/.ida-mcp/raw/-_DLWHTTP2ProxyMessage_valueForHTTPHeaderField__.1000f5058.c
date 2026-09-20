// -[DLWHTTP2ProxyMessage valueForHTTPHeaderField:] @ 0x1000f5058
id __cdecl -[DLWHTTP2ProxyMessage valueForHTTPHeaderField:](DLWHTTP2ProxyMessage *self, SEL a2, id a3)
{
  void *v4; // x19
  void *v5; // x21
  NSMutableArray *rawHeaders; // x0
  NSMutableArray *v8; // x20
  void *v9; // x0
  void *v10; // x21
  __int64 v11; // x25
  void *i; // x26
  void *v13; // x22
  void *v14; // x23
  unsigned __int8 v15; // w24
  __int128 v16; // [xsp+0h] [xbp-120h] BYREF
  __int128 v17; // [xsp+10h] [xbp-110h]
  __int128 v18; // [xsp+20h] [xbp-100h]
  __int128 v19; // [xsp+30h] [xbp-F0h]
  _BYTE v20[128]; // [xsp+48h] [xbp-D8h] BYREF

  if ( !a3 )
    return objc_autoreleaseReturnValue(0);
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "lowercaseString"));
  if ( -[NSMutableDictionary count](self->_headers, "count") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](self->_headers, "objectForKeyedSubscript:", v4));
  }
  else
  {
    rawHeaders = self->_rawHeaders;
    if ( rawHeaders )
    {
      v18 = 0u;
      v19 = 0u;
      v16 = 0u;
      v17 = 0u;
      v8 = objc_retain(rawHeaders);
      v9 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
             v8,
             "countByEnumeratingWithState:objects:count:",
             &v16,
             v20,
             16);
      if ( v9 )
      {
        v10 = v9;
        v11 = *(_QWORD *)v17;
        while ( 2 )
        {
          for ( i = 0; i != v10; i = (char *)i + 1 )
          {
            if ( *(_QWORD *)v17 != v11 )
              objc_enumerationMutation(v8);
            v13 = *(void **)(*((_QWORD *)&v16 + 1) + 8LL * (_QWORD)i);
            v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "name", (_QWORD)v16));
            v15 = (unsigned __int8)objc_msgSend(v14, "isEqualToString:", v4);
            objc_release(v14);
            if ( (v15 & 1) != 0 )
            {
              v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "value"));
              objc_release(v8);
              goto LABEL_17;
            }
          }
          v10 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
                  v8,
                  "countByEnumeratingWithState:objects:count:",
                  &v16,
                  v20,
                  16);
          if ( v10 )
            continue;
          break;
        }
      }
      objc_release(v8);
    }
    v5 = 0;
  }
LABEL_17:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
