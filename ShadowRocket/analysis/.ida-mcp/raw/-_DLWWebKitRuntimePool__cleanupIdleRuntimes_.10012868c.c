// -[DLWWebKitRuntimePool _cleanupIdleRuntimes] @ 0x10012868c
void __cdecl -[DLWWebKitRuntimePool _cleanupIdleRuntimes](DLWWebKitRuntimePool *self, SEL a2)
{
  double Current; // d8
  NSMutableArray *v4; // x21
  void *v5; // x20
  void *v6; // x0
  void *v7; // x21
  __int64 v8; // x23
  double v9; // d9
  void *i; // x24
  void *v11; // x22
  double v12; // d0
  double v13; // d11
  double v14; // d0
  double v15; // d0
  double v16; // d0
  double v17; // d0
  __int128 v19; // [xsp+0h] [xbp-130h] BYREF
  __int128 v20; // [xsp+10h] [xbp-120h]
  __int128 v21; // [xsp+20h] [xbp-110h]
  __int128 v22; // [xsp+30h] [xbp-100h]
  _BYTE v23[128]; // [xsp+48h] [xbp-E8h] BYREF

  Current = CFAbsoluteTimeGetCurrent();
  v19 = 0u;
  v20 = 0u;
  v21 = 0u;
  v22 = 0u;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntimePool pool](self, "pool", 0));
  v5 = -[NSMutableArray copy](v4, "copy");
  objc_release(v4);
  v6 = objc_msgSend(v5, "countByEnumeratingWithState:objects:count:", &v19, v23, 16);
  if ( v6 )
  {
    v7 = v6;
    v8 = *(_QWORD *)v20;
    v9 = 0.0;
    do
    {
      for ( i = 0; i != v7; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v20 != v8 )
          objc_enumerationMutation(v5);
        v11 = *(void **)(*((_QWORD *)&v19 + 1) + 8LL * (_QWORD)i);
        if ( ((unsigned int)objc_msgSend(v11, "busy") & 1) == 0 )
        {
          objc_msgSend(v11, "lastUsed");
          v13 = Current - v12;
          -[DLWWebKitRuntimePool idleTimeout](self, "idleTimeout");
          if ( v13 < v14 || ((unsigned int)objc_msgSend(v11, "idleReset") & 1) != 0 )
          {
            -[DLWWebKitRuntimePool idleTimeout](self, "idleTimeout");
            if ( v13 < v15 )
            {
              -[DLWWebKitRuntimePool idleTimeout](self, "idleTimeout");
              v17 = v16 - v13;
              if ( v17 < v9 || v9 == 0.0 )
                v9 = v17;
            }
          }
          else
          {
            objc_msgSend(v11, "hardResetForIdleTimeout");
          }
        }
      }
      v7 = objc_msgSend(v5, "countByEnumeratingWithState:objects:count:", &v19, v23, 16);
    }
    while ( v7 );
    objc_release(v5);
    if ( v9 > 0.0 )
      -[DLWWebKitRuntimePool scheduleCleanupTimerWithDelay:](self, "scheduleCleanupTimerWithDelay:", v9);
  }
  else
  {
    objc_release(v5);
  }
}
