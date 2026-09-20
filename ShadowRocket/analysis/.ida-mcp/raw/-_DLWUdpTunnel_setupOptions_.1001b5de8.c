// -[DLWUdpTunnel setupOptions] @ 0x1001b5de8 size=0x3d0
void __cdecl -[DLWUdpTunnel setupOptions](DLWUdpTunnel *self, SEL a2)
{
  DLWLogger *v2; // x20
  id v3; // x20
  NSMutableIndexSet *v4; // x21
  void *v5; // x0
  void *v6; // x19
  void *v7; // x0
  void *v8; // x24
  __int64 v9; // x19
  void *i; // x22
  void *v11; // x25
  NSMutableIndexSet *v12; // x26
  void *v13; // x21
  void *v14; // x27
  unsigned __int16 v15; // w20
  void *v16; // x21
  void *v17; // x27
  unsigned __int16 v18; // w28
  NSMutableIndexSet *v19; // x27
  unsigned __int16 v20; // w20
  void *v21; // [xsp+0h] [xbp-140h]
  id v22; // [xsp+8h] [xbp-138h]
  id obj; // [xsp+10h] [xbp-130h]
  __int128 v25; // [xsp+20h] [xbp-120h] BYREF
  __int128 v26; // [xsp+30h] [xbp-110h]
  __int128 v27; // [xsp+40h] [xbp-100h]
  __int128 v28; // [xsp+50h] [xbp-F0h]
  _BYTE v29[128]; // [xsp+60h] [xbp-E0h] BYREF

  if ( byte_100804E10 == 1 )
  {
    v2 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v2, "log:format:", 3, CFSTR("udp tunnel load options"));
    objc_release(v2);
  }
  v3 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  -[DLWUdpTunnel setRelayEnabled:](
    self,
    "setRelayEnabled:",
    objc_msgSend(v3, "boolForKey:", CFSTR("group.com.liguangming.UDPSocketRelayEnabled")));
  -[DLWUdpTunnel setVerbose:](
    self,
    "setVerbose:",
    objc_msgSend(v3, "boolForKey:", CFSTR("group.com.liguangming.ProxyLoggingEnabled")));
  -[DLWUdpTunnel setTimeout:](
    self,
    "setTimeout:",
    (double)(__int64)objc_msgSend(v3, "integerForKey:", CFSTR("group.com.liguangming.UDPSocketActiveTimeout")));
  -[DLWUdpTunnel setMaxClients:](
    self,
    "setMaxClients:",
    objc_msgSend(v3, "integerForKey:", CFSTR("group.com.liguangming.UDPSocketMaxClients")));
  -[DLWUdpTunnel setDisableSTUN:](
    self,
    "setDisableSTUN:",
    objc_msgSend(v3, "boolForKey:", CFSTR("group.com.liguangming.UDPSocketDisableSTUN")));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel allowPorts](self, "allowPorts"));
  -[NSMutableIndexSet removeAllIndexes](v4, "removeAllIndexes");
  objc_release(v4);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "stringForKey:", CFSTR("group.com.liguangming.UDPSocketAllowPorts")));
  v6 = v5;
  if ( v5 && objc_msgSend(v5, "length") )
  {
    v21 = v6;
    v22 = v3;
    v25 = 0u;
    v26 = 0u;
    v27 = 0u;
    v28 = 0u;
    obj = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "componentsSeparatedByString:", CFSTR(",")));
    v7 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v25, v29, 16);
    if ( !v7 )
      goto LABEL_21;
    v8 = v7;
    v9 = *(_QWORD *)v26;
    while ( 1 )
    {
      for ( i = 0; i != v8; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v26 != v9 )
          objc_enumerationMutation(obj);
        v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(*(id *)(*((_QWORD *)&v25 + 1) + 8LL * (_QWORD)i), "dlw_stripSpace"));
        if ( (unsigned int)objc_msgSend(v11, "containsString:", CFSTR("-")) )
        {
          v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "componentsSeparatedByString:", CFSTR("-")));
          v13 = objc_retainAutoreleasedReturnValue(-[NSMutableIndexSet firstObject](v12, "firstObject"));
          v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "dlw_stripSpace"));
          v15 = (unsigned __int16)objc_msgSend(v14, "intValue");
          objc_release(v14);
          objc_release(v13);
          v16 = objc_retainAutoreleasedReturnValue(-[NSMutableIndexSet lastObject](v12, "lastObject"));
          v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "dlw_stripSpace"));
          v18 = (unsigned __int16)objc_msgSend(v17, "intValue");
          objc_release(v17);
          objc_release(v16);
          if ( v18 > (unsigned int)v15 )
          {
            v19 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel allowPorts](self, "allowPorts"));
            -[NSMutableIndexSet addIndexesInRange:](v19, "addIndexesInRange:", v15, v18 - v15 + 1);
LABEL_17:
            objc_release(v19);
            goto LABEL_18;
          }
          if ( v18 == v15 )
          {
            v19 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel allowPorts](self, "allowPorts"));
            -[NSMutableIndexSet addIndex:](v19, "addIndex:", v18);
            goto LABEL_17;
          }
        }
        else
        {
          if ( !objc_msgSend(v11, "length") )
            goto LABEL_19;
          v20 = (unsigned __int16)objc_msgSend(v11, "intValue");
          v12 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel allowPorts](self, "allowPorts"));
          -[NSMutableIndexSet addIndex:](v12, "addIndex:", v20);
        }
LABEL_18:
        objc_release(v12);
LABEL_19:
        objc_release(v11);
      }
      v8 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v25, v29, 16);
      if ( !v8 )
      {
LABEL_21:
        objc_release(obj);
        v6 = v21;
        v3 = v22;
        break;
      }
    }
  }
  objc_release(v6);
  objc_release(v3);
}