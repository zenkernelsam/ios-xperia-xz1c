// -[DLWUdpSocket sendPendingPackets] @ 0x1000203bc
void __cdecl -[DLWUdpSocket sendPendingPackets](DLWUdpSocket *self, SEL a2)
{
  NSMutableArray *v3; // x20
  void *v4; // x0
  void *v5; // x21
  __int64 v6; // x26
  __int64 v7; // x27
  void *v8; // x28
  __int64 v9; // x22
  NSMutableArray *v10; // x21
  NSString *v11; // x22
  __int64 v12; // x23
  int *v13; // x0
  NSString *v14; // x21
  NSMutableArray *v15; // x19
  __int128 v16; // [xsp+20h] [xbp-120h] BYREF
  __int128 v17; // [xsp+30h] [xbp-110h]
  __int128 v18; // [xsp+40h] [xbp-100h]
  __int128 v19; // [xsp+50h] [xbp-F0h]
  _BYTE v20[128]; // [xsp+60h] [xbp-E0h] BYREF

  v16 = 0u;
  v17 = 0u;
  v18 = 0u;
  v19 = 0u;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket pendingPackets](self, "pendingPackets"));
  v4 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
         v3,
         "countByEnumeratingWithState:objects:count:",
         &v16,
         v20,
         16);
  if ( v4 )
  {
    v5 = v4;
    v6 = 0;
    v7 = *(_QWORD *)v17;
    while ( 2 )
    {
      v8 = 0;
      v9 = v6;
      v6 += (__int64)v5;
      do
      {
        if ( *(_QWORD *)v17 != v7 )
          objc_enumerationMutation(v3);
        if ( send(
               self->socketFD,
               objc_msgSend(objc_retainAutorelease(*(id *)(*((_QWORD *)&v16 + 1) + 8LL * (_QWORD)v8)), "bytes"),
               (size_t)objc_msgSend(*(id *)(*((_QWORD *)&v16 + 1) + 8LL * (_QWORD)v8), "length"),
               0) < 0 )
        {
          if ( v9 )
          {
            v10 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket pendingPackets](self, "pendingPackets"));
            -[NSMutableArray removeObjectsInRange:](v10, "removeObjectsInRange:", 0, v9);
            objc_release(v10);
          }
          if ( *__error() == 35 )
          {
            -[DLWUdpSocket resumeWriteSource](self, "resumeWriteSource");
          }
          else
          {
            v11 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket host](self, "host"));
            v12 = -[DLWUdpSocket port](self, "port");
            v13 = __error();
            v14 = objc_retainAutoreleasedReturnValue(
                    +[NSString stringWithFormat:](
                      &OBJC_CLASS___NSString,
                      "stringWithFormat:",
                      CFSTR("send error => %@:%hu, %s"),
                      v11,
                      v12,
                      strerror(*v13)));
            objc_release(v11);
            -[DLWUdpSocket closeWithReason:](self, "closeWithReason:", v14);
            objc_release(v14);
          }
          goto LABEL_15;
        }
        ++v9;
        v8 = (char *)v8 + 1;
      }
      while ( v5 != v8 );
      v5 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
             v3,
             "countByEnumeratingWithState:objects:count:",
             &v16,
             v20,
             16);
      if ( v5 )
        continue;
      break;
    }
  }
LABEL_15:
  objc_release(v3);
  v15 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket pendingPackets](self, "pendingPackets"));
  -[NSMutableArray removeAllObjects](v15, "removeAllObjects");
  objc_release(v15);
}
