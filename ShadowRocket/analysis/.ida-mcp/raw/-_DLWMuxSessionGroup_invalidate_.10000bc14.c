// -[DLWMuxSessionGroup invalidate] @ 0x10000bc14 size=0x178
void __cdecl -[DLWMuxSessionGroup invalidate](DLWMuxSessionGroup *self, SEL a2)
{
  DLWDispatchTimer *idleCleanupTimer; // x0
  DLWDispatchTimer *v4; // x0
  DLWMuxSession *session; // x0
  DLWMuxSession *v6; // x0
  id v7; // x20
  void *v8; // x0
  void *v9; // x21
  __int64 v10; // x22
  void *v11; // x23
  void *v12; // x0
  GCDLinkedMap *map; // x0
  __int128 v14; // [xsp+0h] [xbp-100h] BYREF
  __int128 v15; // [xsp+10h] [xbp-F0h]
  __int128 v16; // [xsp+20h] [xbp-E0h]
  __int128 v17; // [xsp+30h] [xbp-D0h]
  _BYTE v18[128]; // [xsp+48h] [xbp-B8h] BYREF

  idleCleanupTimer = self->_idleCleanupTimer;
  if ( idleCleanupTimer )
  {
    -[DLWDispatchTimer stop](idleCleanupTimer, "stop");
    v4 = self->_idleCleanupTimer;
    self->_idleCleanupTimer = 0;
    objc_release(v4);
  }
  if ( self->_isSingleMode )
  {
    session = self->_session;
    if ( session )
    {
      -[DLWMuxSession invalidate](session, "invalidate");
      v6 = self->_session;
      self->_session = 0;
      objc_release(v6);
    }
  }
  else
  {
    v16 = 0u;
    v17 = 0u;
    v14 = 0u;
    v15 = 0u;
    v7 = objc_retainAutoreleasedReturnValue(-[GCDLinkedMap objectEnumerator](self->_map, "objectEnumerator", 0));
    v8 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v14, v18, 16);
    if ( v8 )
    {
      v9 = v8;
      v10 = *(_QWORD *)v15;
      do
      {
        v11 = 0;
        do
        {
          if ( *(_QWORD *)v15 != v10 )
            objc_enumerationMutation(v7);
          v12 = *(void **)(*((_QWORD *)&v14 + 1) + 8LL * (_QWORD)v11);
          if ( v12 )
            objc_msgSend(v12, "invalidate");
          v11 = (char *)v11 + 1;
        }
        while ( v9 != v11 );
        v9 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v14, v18, 16);
      }
      while ( v9 );
    }
    objc_release(v7);
    -[GCDLinkedMap removeAllObjects](self->_map, "removeAllObjects");
    map = self->_map;
    self->_map = 0;
    objc_release(map);
  }
}