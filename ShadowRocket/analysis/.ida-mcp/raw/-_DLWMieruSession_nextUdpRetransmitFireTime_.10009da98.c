// -[DLWMieruSession nextUdpRetransmitFireTime] @ 0x10009da98 size=0x214
double __cdecl -[DLWMieruSession nextUdpRetransmitFireTime](DLWMieruSession *self, SEL a2)
{
  unsigned int v3; // w0
  double result; // d0
  NSMutableDictionary *v5; // x20
  void *v6; // x19
  void *v7; // x0
  void *v8; // x20
  __int64 v9; // x23
  double v10; // d8
  void *i; // x24
  void *v12; // x0
  void *v13; // x22
  void *v14; // x21
  void *v15; // x0
  void *v16; // x22
  __int64 v17; // x25
  void *j; // x26
  double v19; // d0
  __int128 v20; // [xsp+0h] [xbp-1F0h] BYREF
  __int128 v21; // [xsp+10h] [xbp-1E0h]
  __int128 v22; // [xsp+20h] [xbp-1D0h]
  __int128 v23; // [xsp+30h] [xbp-1C0h]
  __int128 v24; // [xsp+40h] [xbp-1B0h] BYREF
  __int128 v25; // [xsp+50h] [xbp-1A0h]
  __int128 v26; // [xsp+60h] [xbp-190h]
  __int128 v27; // [xsp+70h] [xbp-180h]
  _BYTE v28[128]; // [xsp+88h] [xbp-168h] BYREF
  _BYTE v29[128]; // [xsp+108h] [xbp-E8h] BYREF

  v3 = -[DLWMieruSession udpTransport](self, "udpTransport");
  result = 0.0;
  if ( v3 )
  {
    v26 = 0u;
    v27 = 0u;
    v24 = 0u;
    v25 = 0u;
    v5 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession streams](self, "streams"));
    v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary allValues](v5, "allValues"));
    objc_release(v5);
    v7 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v24, v29, 16);
    if ( v7 )
    {
      v8 = v7;
      v9 = *(_QWORD *)v25;
      v10 = 1.79769313e308;
      do
      {
        for ( i = 0; i != v8; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v25 != v9 )
            objc_enumerationMutation(v6);
          v12 = *(void **)(*((_QWORD *)&v24 + 1) + 8LL * (_QWORD)i);
          v20 = 0u;
          v21 = 0u;
          v22 = 0u;
          v23 = 0u;
          v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "sendBuffer", 0));
          v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "allValues"));
          objc_release(v13);
          v15 = objc_msgSend(v14, "countByEnumeratingWithState:objects:count:", &v20, v28, 16);
          if ( v15 )
          {
            v16 = v15;
            v17 = *(_QWORD *)v21;
            do
            {
              for ( j = 0; j != v16; j = (char *)j + 1 )
              {
                if ( *(_QWORD *)v21 != v17 )
                  objc_enumerationMutation(v14);
                objc_msgSend(*(id *)(*((_QWORD *)&v20 + 1) + 8LL * (_QWORD)j), "nextTxTime");
                if ( v10 >= v19 )
                  v10 = v19;
              }
              v16 = objc_msgSend(v14, "countByEnumeratingWithState:objects:count:", &v20, v28, 16);
            }
            while ( v16 );
          }
          objc_release(v14);
        }
        v8 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v24, v29, 16);
      }
      while ( v8 );
    }
    else
    {
      v10 = 1.79769313e308;
    }
    objc_release(v6);
    result = 0.0;
    if ( v10 != 1.79769313e308 )
      return v10;
  }
  return result;
}