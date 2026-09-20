// -[DLWDNSTunnel writeDNSQuery:type:] @ 0x1000e36e0 size=0x328
void __cdecl -[DLWDNSTunnel writeDNSQuery:type:](DLWDNSTunnel *self, SEL a2, id a3, unsigned __int64 a4)
{
  NSMutableSet *v4; // x22
  NSMutableSet *v5; // x25
  id v8; // x26
  NSMutableSet *v9; // x0
  const __CFString *v10; // x8
  void *v11; // x0
  void *v12; // x24
  void *v13; // x23
  NSMutableSet *v14; // x19
  __int64 v15; // x28
  NSMutableDictionary *v16; // x22
  void *v17; // x27
  NSMutableSet *v18; // x20
  int v19; // w25
  void *v20; // x22
  id v21; // x21
  void *v22; // x26
  unsigned __int8 v23; // w28
  void *v24; // x0
  DLWDNSTunnel *v25; // [xsp+8h] [xbp-148h]
  const __CFString *v26; // [xsp+10h] [xbp-140h]
  NSMutableSet *obj; // [xsp+18h] [xbp-138h]
  unsigned __int64 v28; // [xsp+20h] [xbp-130h]
  __int64 v29; // [xsp+28h] [xbp-128h]
  __int128 v30; // [xsp+30h] [xbp-120h] BYREF
  __int128 v31; // [xsp+40h] [xbp-110h]
  __int128 v32; // [xsp+50h] [xbp-100h]
  __int128 v33; // [xsp+60h] [xbp-F0h]
  _BYTE v34[128]; // [xsp+70h] [xbp-E0h] BYREF

  v8 = objc_retain(a3);
  if ( a4 )
  {
    if ( a4 == 3 )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel fallbackServers](self, "fallbackServers"));
      v10 = CFSTR("fallback");
    }
    else if ( a4 == 2 )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel directServers](self, "directServers"));
      v10 = CFSTR("direct");
    }
    else
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel systemServers](self, "systemServers"));
      v10 = CFSTR("system");
    }
  }
  else
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel dnsSockets](self, "dnsSockets"));
    v10 = CFSTR("any");
  }
  v26 = v10;
  v32 = 0u;
  v33 = 0u;
  v30 = 0u;
  v31 = 0u;
  obj = objc_retain(v9);
  v11 = -[NSMutableSet countByEnumeratingWithState:objects:count:](
          obj,
          "countByEnumeratingWithState:objects:count:",
          &v30,
          v34,
          16);
  if ( v11 )
  {
    v12 = v11;
    v28 = a4;
    v29 = *(_QWORD *)v31;
    v25 = self;
    do
    {
      v13 = 0;
      do
      {
        v14 = v4;
        if ( *(_QWORD *)v31 != v29 )
          objc_enumerationMutation(obj);
        v15 = *(_QWORD *)(*((_QWORD *)&v30 + 1) + 8LL * (_QWORD)v13);
        v16 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel dnsSockets](self, "dnsSockets"));
        v17 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v16, "objectForKeyedSubscript:", v15));
        objc_release(v16);
        if ( !v17 )
        {
          v4 = v14;
          goto LABEL_29;
        }
        v4 = v14;
        if ( !a4 )
        {
          v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel assignServers](self, "assignServers"));
          if ( (unsigned int)-[NSMutableSet containsObject:](v5, "containsObject:", v15) )
            goto LABEL_19;
          if ( ((unsigned int)objc_msgSend(v17, "isAvaiable") & 1) != 0 )
          {
LABEL_21:
            v18 = v5;
            v19 = 0;
          }
          else
          {
            v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel systemServers](self, "systemServers"));
            if ( ((unsigned int)-[NSMutableSet containsObject:](v4, "containsObject:", v15) & 1) == 0 )
            {
              objc_release(v4);
LABEL_19:
              objc_release(v5);
              goto LABEL_29;
            }
            v14 = v4;
            v18 = v5;
            v19 = 1;
          }
          v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "dnsServer"));
          v21 = v8;
          v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "host"));
          v23 = (unsigned __int8)objc_msgSend(v20, "isProxyOverHost:", v22);
          objc_release(v22);
          objc_release(v20);
          if ( v19 )
          {
            v4 = v14;
            objc_release(v14);
            if ( v28 )
              goto LABEL_24;
LABEL_26:
            v5 = v18;
            objc_release(v18);
            v8 = v21;
            self = v25;
          }
          else
          {
            v4 = v14;
            if ( !v28 )
              goto LABEL_26;
LABEL_24:
            v8 = v21;
            self = v25;
            v5 = v18;
          }
          a4 = v28;
          if ( (v23 & 1) != 0 )
            goto LABEL_29;
          goto LABEL_28;
        }
        if ( a4 != 1 )
          goto LABEL_21;
LABEL_28:
        objc_msgSend(v8, "writeTo:type:", v17, v26);
LABEL_29:
        objc_release(v17);
        v13 = (char *)v13 + 1;
      }
      while ( v12 != v13 );
      v24 = -[NSMutableSet countByEnumeratingWithState:objects:count:](
              obj,
              "countByEnumeratingWithState:objects:count:",
              &v30,
              v34,
              16);
      v12 = v24;
    }
    while ( v24 );
  }
  objc_release(obj);
  objc_release(obj);
  objc_release(v8);
}