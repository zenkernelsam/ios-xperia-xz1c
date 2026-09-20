// -[DLWMkcpSendingWindow remove:] @ 0x1004521a8
bool __cdecl -[DLWMkcpSendingWindow remove:](DLWMkcpSendingWindow *self, SEL a2, unsigned int a3)
{
  bool v5; // w24
  NSMutableArray *v6; // x19
  void *v7; // x0
  void *v8; // x23
  __int64 v9; // x26
  __int64 v10; // x27
  __int64 v11; // x28
  __int64 v12; // x22
  void *v13; // x25
  unsigned int v14; // w0
  NSMutableArray *v15; // x20
  __int128 v17; // [xsp+0h] [xbp-120h] BYREF
  __int128 v18; // [xsp+10h] [xbp-110h]
  __int128 v19; // [xsp+20h] [xbp-100h]
  __int128 v20; // [xsp+30h] [xbp-F0h]
  _BYTE v21[128]; // [xsp+40h] [xbp-E0h] BYREF

  if ( -[DLWMkcpSendingWindow isEmpty](self, "isEmpty") )
    return 0;
  v19 = 0u;
  v20 = 0u;
  v17 = 0u;
  v18 = 0u;
  v6 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWindow cache](self, "cache", 0));
  v7 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
         v6,
         "countByEnumeratingWithState:objects:count:",
         &v17,
         v21,
         16);
  if ( v7 )
  {
    v8 = v7;
    v9 = 0;
    v10 = *(_QWORD *)v18;
LABEL_5:
    v11 = 0;
    v12 = v9;
    v9 += (__int64)v8;
    while ( 1 )
    {
      if ( *(_QWORD *)v18 != v10 )
        objc_enumerationMutation(v6);
      v13 = *(void **)(*((_QWORD *)&v17 + 1) + 8 * v11);
      v14 = (unsigned int)objc_msgSend(v13, "number");
      v5 = v14 <= a3;
      if ( v14 > a3 )
        break;
      if ( (unsigned int)objc_msgSend(v13, "number") == a3 )
      {
        if ( -[DLWMkcpSendingWindow totalInFlightSize](self, "totalInFlightSize") )
          -[DLWMkcpSendingWindow setTotalInFlightSize:](
            self,
            "setTotalInFlightSize:",
            -[DLWMkcpSendingWindow totalInFlightSize](self, "totalInFlightSize") - 1);
        v15 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWindow cache](self, "cache"));
        -[NSMutableArray removeObjectAtIndex:](v15, "removeObjectAtIndex:", v12);
        objc_release(v15);
        v5 = 1;
        break;
      }
      ++v12;
      if ( v8 == (void *)++v11 )
      {
        v8 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
               v6,
               "countByEnumeratingWithState:objects:count:",
               &v17,
               v21,
               16);
        v5 = 0;
        if ( v8 )
          goto LABEL_5;
        break;
      }
    }
  }
  else
  {
    v5 = 0;
  }
  objc_release(v6);
  return v5;
}
