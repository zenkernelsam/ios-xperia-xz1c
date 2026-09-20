// -[DLWDNSIPv6Probe finishProbeWithKey:generation:enabled:] @ 0x10018c580
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWDNSIPv6Probe finishProbeWithKey:generation:enabled:](
        DLWDNSIPv6Probe *self,
        SEL a2,
        id a3,
        unsigned __int64 a4,
        bool a5)
{
  _BOOL8 v5; // x20
  id v8; // x19
  NSMutableArray *v9; // x22
  void *v10; // x23
  NSMutableArray *v11; // x21
  id v12; // x21
  void *v13; // x0
  void *v14; // x22
  __int64 v15; // x23
  void *v16; // x24
  __int128 v17; // [xsp+0h] [xbp-110h] BYREF
  __int128 v18; // [xsp+10h] [xbp-100h]
  __int128 v19; // [xsp+20h] [xbp-F0h]
  __int128 v20; // [xsp+30h] [xbp-E0h]
  _BYTE v21[128]; // [xsp+48h] [xbp-C8h] BYREF

  v5 = a5;
  v8 = objc_retain(a3);
  if ( -[DLWDNSIPv6Probe isCurrentProbeWithKey:generation:](self, "isCurrentProbeWithKey:generation:", v8, a4) )
  {
    -[DLWDNSIPv6Probe setActiveQuery:](self, "setActiveQuery:", 0);
    -[DLWDNSIPv6Probe setInFlightKey:](self, "setInFlightKey:", 0);
    -[DLWDNSIPv6Probe setCacheKey:](self, "setCacheKey:", v8);
    -[DLWDNSIPv6Probe setCacheValid:](self, "setCacheValid:", 1);
    -[DLWDNSIPv6Probe setCacheResult:](self, "setCacheResult:", v5);
    -[DLWDNSIPv6Probe setCacheExpireTime:](self, "setCacheExpireTime:", CFAbsoluteTimeGetCurrent() + 30.0);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSIPv6Probe completions](self, "completions"));
    v10 = -[NSMutableArray copy](v9, "copy");
    objc_release(v9);
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSIPv6Probe completions](self, "completions"));
    -[NSMutableArray removeAllObjects](v11, "removeAllObjects");
    objc_release(v11);
    v19 = 0u;
    v20 = 0u;
    v17 = 0u;
    v18 = 0u;
    v12 = objc_retain(v10);
    v13 = objc_msgSend(v12, "countByEnumeratingWithState:objects:count:", &v17, v21, 16);
    if ( v13 )
    {
      v14 = v13;
      v15 = *(_QWORD *)v18;
      do
      {
        v16 = 0;
        do
        {
          if ( *(_QWORD *)v18 != v15 )
            objc_enumerationMutation(v12);
          (*(void (__fastcall **)(_QWORD))(*(_QWORD *)(*((_QWORD *)&v17 + 1) + 8LL * (_QWORD)v16) + 16LL))(*(_QWORD *)(*((_QWORD *)&v17 + 1) + 8LL * (_QWORD)v16));
          v16 = (char *)v16 + 1;
        }
        while ( v14 != v16 );
        v14 = objc_msgSend(v12, "countByEnumeratingWithState:objects:count:", &v17, v21, 16);
      }
      while ( v14 );
    }
    objc_release(v12);
    objc_release(v12);
  }
  objc_release(v8);
}
