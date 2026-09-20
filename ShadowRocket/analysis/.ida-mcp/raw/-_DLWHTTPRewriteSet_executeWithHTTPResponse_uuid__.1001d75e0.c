// -[DLWHTTPRewriteSet executeWithHTTPResponse:uuid:] @ 0x1001d75e0
bool __cdecl -[DLWHTTPRewriteSet executeWithHTTPResponse:uuid:](DLWHTTPRewriteSet *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  NSMutableArray *v8; // x22
  void *v9; // x0
  void *v10; // x23
  __int64 v11; // x25
  void *i; // x26
  DLWHTTPRewriteRule *v13; // x24
  bool v14; // w23
  __int128 v16; // [xsp+0h] [xbp-120h] BYREF
  __int128 v17; // [xsp+10h] [xbp-110h]
  __int128 v18; // [xsp+20h] [xbp-100h]
  __int128 v19; // [xsp+30h] [xbp-F0h]
  _BYTE v20[128]; // [xsp+48h] [xbp-D8h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  self->_responseEnabled = 0;
  v16 = 0u;
  v17 = 0u;
  v18 = 0u;
  v19 = 0u;
  v8 = objc_retain(self->_rules);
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
        v13 = *(DLWHTTPRewriteRule **)(*((_QWORD *)&v16 + 1) + 8LL * (_QWORD)i);
        if ( !-[DLWHTTPRewriteRule executeActionsForHTTPResponse:uuid:](
                v13,
                "executeActionsForHTTPResponse:uuid:",
                v6,
                v7,
                (_QWORD)v16) )
        {
          v14 = 0;
          self->_mockRule = v13;
          goto LABEL_11;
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
  v14 = 1;
LABEL_11:
  objc_release(v8);
  objc_release(v7);
  objc_release(v6);
  return v14;
}
