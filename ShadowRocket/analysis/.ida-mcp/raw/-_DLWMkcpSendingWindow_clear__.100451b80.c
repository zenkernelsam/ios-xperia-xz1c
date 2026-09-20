// -[DLWMkcpSendingWindow clear:] @ 0x100451b80
void __cdecl -[DLWMkcpSendingWindow clear:](DLWMkcpSendingWindow *self, SEL a2, unsigned int a3)
{
  NSMutableArray *v5; // x20
  void *v6; // x0
  void *v7; // x22
  unsigned int v8; // w23
  __int64 v9; // x24
  void *v10; // x25
  unsigned int v11; // w26
  __int128 v12; // [xsp+0h] [xbp-120h] BYREF
  __int128 v13; // [xsp+10h] [xbp-110h]
  __int128 v14; // [xsp+20h] [xbp-100h]
  __int128 v15; // [xsp+30h] [xbp-F0h]
  _BYTE v16[128]; // [xsp+48h] [xbp-D8h] BYREF

  v12 = 0u;
  v13 = 0u;
  v14 = 0u;
  v15 = 0u;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWindow cache](self, "cache", 0));
  v6 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
         v5,
         "countByEnumeratingWithState:objects:count:",
         &v12,
         v16,
         16);
  if ( !v6 )
    goto LABEL_13;
  v7 = v6;
  v8 = 0;
  v9 = *(_QWORD *)v13;
  while ( 2 )
  {
    v10 = 0;
    v11 = v8;
    v8 += (unsigned int)v7;
    do
    {
      if ( *(_QWORD *)v13 != v9 )
        objc_enumerationMutation(v5);
      if ( (unsigned int)objc_msgSend(*(id *)(*((_QWORD *)&v12 + 1) + 8LL * (_QWORD)v10), "number") >= a3 )
      {
        v8 = v11;
        goto LABEL_11;
      }
      ++v11;
      v10 = (char *)v10 + 1;
    }
    while ( v7 != v10 );
    v7 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
           v5,
           "countByEnumeratingWithState:objects:count:",
           &v12,
           v16,
           16);
    if ( v7 )
      continue;
    break;
  }
LABEL_11:
  objc_release(v5);
  if ( v8 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWindow cache](self, "cache"));
    -[NSMutableArray removeObjectsInRange:](v5, "removeObjectsInRange:", 0, v8);
LABEL_13:
    objc_release(v5);
  }
}
