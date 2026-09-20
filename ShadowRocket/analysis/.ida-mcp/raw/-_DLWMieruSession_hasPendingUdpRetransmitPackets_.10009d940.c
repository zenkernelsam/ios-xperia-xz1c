// -[DLWMieruSession hasPendingUdpRetransmitPackets] @ 0x10009d940 size=0x158
bool __cdecl -[DLWMieruSession hasPendingUdpRetransmitPackets](DLWMieruSession *self, SEL a2)
{
  NSMutableDictionary *v3; // x20
  void *v4; // x19
  void *v5; // x20
  __int64 v6; // x23
  void *i; // x24
  void *v8; // x21
  void *v9; // x22
  __int128 v11; // [xsp+0h] [xbp-110h] BYREF
  __int128 v12; // [xsp+10h] [xbp-100h]
  __int128 v13; // [xsp+20h] [xbp-F0h]
  __int128 v14; // [xsp+30h] [xbp-E0h]
  _BYTE v15[128]; // [xsp+48h] [xbp-C8h] BYREF

  if ( -[DLWMieruSession udpTransport](self, "udpTransport") )
  {
    v13 = 0u;
    v14 = 0u;
    v11 = 0u;
    v12 = 0u;
    v3 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession streams](self, "streams", 0));
    v4 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary allValues](v3, "allValues"));
    objc_release(v3);
    v5 = objc_msgSend(v4, "countByEnumeratingWithState:objects:count:", &v11, v15, 16);
    if ( v5 )
    {
      v6 = *(_QWORD *)v12;
      while ( 2 )
      {
        for ( i = 0; i != v5; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v12 != v6 )
            objc_enumerationMutation(v4);
          v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(*(id *)(*((_QWORD *)&v11 + 1) + 8LL * (_QWORD)i), "sendBuffer"));
          v9 = objc_msgSend(v8, "count");
          objc_release(v8);
          if ( v9 )
          {
            LOBYTE(v5) = 1;
            goto LABEL_13;
          }
        }
        v5 = objc_msgSend(v4, "countByEnumeratingWithState:objects:count:", &v11, v15, 16);
        if ( v5 )
          continue;
        break;
      }
    }
LABEL_13:
    objc_release(v4);
  }
  else
  {
    LOBYTE(v5) = 0;
  }
  return (char)v5;
}