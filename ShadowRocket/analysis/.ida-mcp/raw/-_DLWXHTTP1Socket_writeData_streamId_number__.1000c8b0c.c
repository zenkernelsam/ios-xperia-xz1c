// -[DLWXHTTP1Socket writeData:streamId:number:] @ 0x1000c8b0c
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWXHTTP1Socket writeData:streamId:number:](
        DLWXHTTP1Socket *self,
        SEL a2,
        id a3,
        unsigned int a4,
        unsigned __int64 a5)
{
  id v6; // x20
  void *v7; // x0
  void *v8; // x21
  __int64 v9; // x24
  void *i; // x27
  __int64 v11; // x23
  unsigned int v12; // w22
  DLWDispatchTimer *v13; // x23
  unsigned int v14; // w0
  const char *v15; // x1
  __int128 v16; // [xsp+0h] [xbp-120h] BYREF
  __int128 v17; // [xsp+10h] [xbp-110h]
  __int128 v18; // [xsp+20h] [xbp-100h]
  __int128 v19; // [xsp+30h] [xbp-F0h]
  _BYTE v20[128]; // [xsp+40h] [xbp-E0h] BYREF

  v6 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket packetBodiesForData:](self, "packetBodiesForData:", a3, *(_QWORD *)&a4, a5));
  v16 = 0u;
  v17 = 0u;
  v18 = 0u;
  v19 = 0u;
  v7 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v16, v20, 16);
  if ( v7 )
  {
    v8 = v7;
    v9 = *(_QWORD *)v17;
    do
    {
      for ( i = 0; i != v8; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v17 != v9 )
          objc_enumerationMutation(v6);
        v11 = *(_QWORD *)(*((_QWORD *)&v16 + 1) + 8LL * (_QWORD)i);
        v12 = -[DLWXHTTPSocket nextScheduledWriteTime](self, "nextScheduledWriteTime");
        if ( v12 || -[NSMutableArray count](self->writeQueue, "count") )
        {
          -[NSMutableArray addObject:](self->writeQueue, "addObject:", v11);
          if ( -[NSMutableArray count](self->writeQueue, "count") == (void *)1 )
          {
            v13 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket timer](self, "timer"));
            v14 = -[DLWXHTTPSocket scMinPostsIntervalMs](self, "scMinPostsIntervalMs");
            if ( v12 <= v14 )
              objc_msgSend_startAfter_((void *)v14, v13, v15, 1000000LL * v14);
            else
              objc_msgSend_startAfter_((void *)v12, v13, v15, 1000000LL * v12);
            objc_release(v13);
          }
        }
        else
        {
          -[DLWXHTTP1Socket doWriteData:](self, "doWriteData:", v11);
        }
      }
      v8 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v16, v20, 16);
    }
    while ( v8 );
  }
  objc_release(v6);
}
