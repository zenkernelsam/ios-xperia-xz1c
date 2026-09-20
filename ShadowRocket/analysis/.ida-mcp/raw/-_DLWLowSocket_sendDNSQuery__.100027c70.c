// -[DLWLowSocket sendDNSQuery:] @ 0x100027c70 size=0x1a0
void __cdecl -[DLWLowSocket sendDNSQuery:](DLWLowSocket *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableSet *v5; // x21
  void *v6; // x0
  void *v7; // x22
  __int64 v8; // x24
  void *v9; // x25
  __int64 v10; // x23
  OS_dispatch_queue *v11; // x20
  __int128 v12; // [xsp+0h] [xbp-110h] BYREF
  __int128 v13; // [xsp+10h] [xbp-100h]
  __int128 v14; // [xsp+20h] [xbp-F0h]
  __int128 v15; // [xsp+30h] [xbp-E0h]
  _BYTE v16[128]; // [xsp+48h] [xbp-C8h] BYREF

  v4 = objc_retain(a3);
  v12 = 0u;
  v13 = 0u;
  v14 = 0u;
  v15 = 0u;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket nameservers](self, "nameservers", 0));
  v6 = -[NSMutableSet countByEnumeratingWithState:objects:count:](
         v5,
         "countByEnumeratingWithState:objects:count:",
         &v12,
         v16,
         16);
  if ( v6 )
  {
    v7 = v6;
    v8 = *(_QWORD *)v13;
    do
    {
      v9 = 0;
      do
      {
        if ( *(_QWORD *)v13 != v8 )
          objc_enumerationMutation(v5);
        v10 = *(_QWORD *)(*((_QWORD *)&v12 + 1) + 8LL * (_QWORD)v9);
        if ( (unsigned int)objc_msgSend(v4, "supportsIPv6") )
        {
          objc_msgSend(v4, "setCount:", (unsigned int)objc_msgSend(v4, "count") + 1);
          -[DLWLowSocket sendDNSQuery:address:type:](self, "sendDNSQuery:address:type:", v4, v10, 28);
        }
        if ( (unsigned int)objc_msgSend(v4, "supportsIPv4") )
        {
          objc_msgSend(v4, "setCount:", (unsigned int)objc_msgSend(v4, "count") + 1);
          -[DLWLowSocket sendDNSQuery:address:type:](self, "sendDNSQuery:address:type:", v4, v10, 1);
        }
        v9 = (char *)v9 + 1;
      }
      while ( v7 != v9 );
      v7 = -[NSMutableSet countByEnumeratingWithState:objects:count:](
             v5,
             "countByEnumeratingWithState:objects:count:",
             &v12,
             v16,
             16);
    }
    while ( v7 );
  }
  objc_release(v5);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
  objc_msgSend(v4, "startWithQueue:", v11);
  objc_release(v11);
  objc_release(v4);
}