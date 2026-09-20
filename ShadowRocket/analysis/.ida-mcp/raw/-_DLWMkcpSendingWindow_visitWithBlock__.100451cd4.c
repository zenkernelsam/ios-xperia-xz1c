// -[DLWMkcpSendingWindow visitWithBlock:] @ 0x100451cd4
void __cdecl -[DLWMkcpSendingWindow visitWithBlock:](DLWMkcpSendingWindow *self, SEL a2, id a3)
{
  unsigned int (__fastcall **v4)(id, _QWORD); // x19
  NSMutableArray *v5; // x20
  void *v6; // x0
  void *v7; // x21
  __int64 v8; // x22
  __int64 v9; // x23
  __int128 v10; // [xsp+0h] [xbp-100h] BYREF
  __int128 v11; // [xsp+10h] [xbp-F0h]
  __int128 v12; // [xsp+20h] [xbp-E0h]
  __int128 v13; // [xsp+30h] [xbp-D0h]
  _BYTE v14[128]; // [xsp+48h] [xbp-B8h] BYREF

  v4 = (unsigned int (__fastcall **)(id, _QWORD))objc_retain(a3);
  if ( !-[DLWMkcpSendingWindow isEmpty](self, "isEmpty") )
  {
    v12 = 0u;
    v13 = 0u;
    v10 = 0u;
    v11 = 0u;
    v5 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWindow cache](self, "cache", 0));
    v6 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
           v5,
           "countByEnumeratingWithState:objects:count:",
           &v10,
           v14,
           16);
    if ( v6 )
    {
      v7 = v6;
      v8 = *(_QWORD *)v11;
LABEL_4:
      v9 = 0;
      while ( 1 )
      {
        if ( *(_QWORD *)v11 != v8 )
          objc_enumerationMutation(v5);
        if ( !v4[2](v4, *(_QWORD *)(*((_QWORD *)&v10 + 1) + 8 * v9)) )
          break;
        if ( v7 == (void *)++v9 )
        {
          v7 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
                 v5,
                 "countByEnumeratingWithState:objects:count:",
                 &v10,
                 v14,
                 16);
          if ( v7 )
            goto LABEL_4;
          break;
        }
      }
    }
    objc_release(v5);
  }
  objc_release(v4);
}
