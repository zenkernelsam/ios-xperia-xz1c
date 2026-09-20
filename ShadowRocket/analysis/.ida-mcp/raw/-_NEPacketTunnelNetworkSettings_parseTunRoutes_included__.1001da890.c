// -[NEPacketTunnelNetworkSettings parseTunRoutes:included:] @ 0x1001da890 size=0x5bc
id __cdecl -[NEPacketTunnelNetworkSettings parseTunRoutes:included:](
        NEPacketTunnelNetworkSettings *self,
        SEL a2,
        id a3,
        bool a4)
{
  _BOOL4 v4; // w19
  id v5; // x20
  __int64 v6; // x1
  id v7; // x21
  id v8; // x23
  void *v9; // x0
  void *v10; // x24
  const __CFString *v11; // x8
  __int64 v12; // x22
  void *v13; // x25
  void *v14; // x21
  void *v15; // x26
  void *v16; // x20
  DLWLogger *v17; // x27
  void *v18; // x28
  void *v19; // x19
  void *v20; // x20
  unsigned int v21; // w8
  DLWLogger *v22; // x20
  DLWLogger *v23; // x28
  DLWLogger *v24; // x19
  DLWLogger *v25; // x0
  uint8x8_t v26; // d0
  int8x8_t v27; // d0
  _BOOL4 v29; // w8
  int v30; // w19
  _DWORD *v31; // x0
  int v32; // w8
  id v33; // x19
  NSNumber *v34; // x28
  DLWLogger *v35; // x19
  void *v36; // x0
  int v38; // [xsp+14h] [xbp-16Ch]
  const __CFString *v39; // [xsp+18h] [xbp-168h]
  id v41; // [xsp+28h] [xbp-158h]
  bool v42; // [xsp+34h] [xbp-14Ch]
  unsigned int v43; // [xsp+38h] [xbp-148h]
  __int128 v44; // [xsp+40h] [xbp-140h] BYREF
  __int128 v45; // [xsp+50h] [xbp-130h]
  __int128 v46; // [xsp+60h] [xbp-120h]
  __int128 v47; // [xsp+70h] [xbp-110h]
  __int32 v48; // [xsp+8Ch] [xbp-F4h] BYREF
  int v49; // [xsp+90h] [xbp-F0h]
  int v50; // [xsp+94h] [xbp-ECh]
  int v51; // [xsp+98h] [xbp-E8h]
  int v52; // [xsp+9Ch] [xbp-E4h] BYREF
  _BYTE v53[128]; // [xsp+A0h] [xbp-E0h] BYREF

  v4 = a4;
  v5 = objc_retain(a3);
  v41 = (id)objc_opt_new(&OBJC_CLASS___DLWIPRoute, v6);
  v42 = v4;
  if ( v4 )
  {
    v43 = 0;
  }
  else
  {
    v7 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
    v43 = (unsigned int)objc_msgSend(v7, "boolForKey:", CFSTR("DLWTailscaleEnable"));
    objc_release(v7);
  }
  v46 = 0u;
  v47 = 0u;
  v44 = 0u;
  v45 = 0u;
  v8 = objc_retain(v5);
  v9 = objc_msgSend(v8, "countByEnumeratingWithState:objects:count:", &v44, v53, 16);
  if ( v9 )
  {
    v10 = v9;
    v11 = CFSTR("excluded");
    v12 = *(_QWORD *)v45;
    if ( v4 )
      v11 = CFSTR("included");
    v39 = v11;
    v38 = !v4;
    do
    {
      v13 = 0;
      do
      {
        if ( *(_QWORD *)v45 != v12 )
          objc_enumerationMutation(v8);
        v14 = *(void **)(*((_QWORD *)&v44 + 1) + 8LL * (_QWORD)v13);
        v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "componentsSeparatedByString:", CFSTR("/")));
        if ( objc_msgSend(v15, "count") != (void *)2 )
        {
          if ( byte_100804E10 != 1 )
            goto LABEL_54;
          v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](v17, "log:format:", 1, CFSTR("tunnel network warn invalid route => %@"), v14);
          goto LABEL_53;
        }
        v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "objectAtIndexedSubscript:", 0));
        v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "dlw_trim"));
        objc_release(v16);
        v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "objectAtIndexedSubscript:", 1));
        v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v18, "dlw_trim"));
        v20 = objc_msgSend(v19, "intValue");
        objc_release(v19);
        objc_release(v18);
        if ( inet_pton(2, (const char *)-[DLWLogger UTF8String](objc_retainAutorelease(v17), "UTF8String"), &v52) )
        {
          v21 = v43;
          if ( (_DWORD)v20 != 10 )
            v21 = 0;
          if ( v21 != 1 || (unsigned __int8)v52 != 100 || (BYTE1(v52) & 0xC0) != 0x40 )
          {
            if ( v42
              || ((v30 = v52) != 0 || (_DWORD)v20 == 31)
              && (v31 = (_DWORD *)sub_100045F34(), (v31[1] & v30) != *v31)
              && (unsigned __int8)v52 != 127 )
            {
              v22 = (DLWLogger *)objc_retainAutoreleasedReturnValue(
                                   -[NEPacketTunnelNetworkSettings subnetMaskWithLength:](
                                     self,
                                     "subnetMaskWithLength:",
                                     (unsigned __int8)v20));
              v23 = (DLWLogger *)objc_msgSend(
                                   objc_alloc((Class)&OBJC_CLASS___NEIPv4Route),
                                   "initWithDestinationAddress:subnetMask:",
                                   v17,
                                   v22);
              objc_msgSend(v41, "addObject:", v23);
              if ( byte_100804E10 == 1 )
              {
                v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
                -[DLWLogger log:format:](v24, "log:format:", 3, CFSTR("tunnel network ipv4 %@ route => %@"), v39, v14);
                objc_release(v24);
              }
              v25 = v23;
LABEL_22:
              objc_release(v25);
              goto LABEL_52;
            }
LABEL_50:
            if ( byte_100804E10 == 1 )
            {
              v22 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              -[DLWLogger log:format:](v22, "log:format:", 1, CFSTR("tunnel network warn invalid route => %@"), v14);
              goto LABEL_52;
            }
            goto LABEL_53;
          }
        }
        else
        {
          if ( !inet_pton(30, (const char *)-[DLWLogger UTF8String](objc_retainAutorelease(v17), "UTF8String"), &v48) )
          {
            if ( byte_100804E10 == 1 )
            {
              v22 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              -[DLWLogger log:format:](v22, "log:format:", 1, CFSTR("tunnel network warn invalid route %@"), v14);
              goto LABEL_52;
            }
            goto LABEL_53;
          }
          v26.i32[0] = v48;
          v27 = (int8x8_t)vmovl_u8(v26).u64[0];
          v29 = vuzp1_s8(v27, v27).u32[0] == 1544649469 && (unsigned __int8)v49 == 161;
          if ( (v29 & v43) != 1 || (_DWORD)v20 != 48 || BYTE1(v49) != 224 )
          {
            v32 = v38;
            if ( v48 )
              v32 = 0;
            if ( v32 != 1 || v49 || v50 || v51 != 0x1000000 )
            {
              v33 = objc_alloc((Class)&OBJC_CLASS___NEIPv6Route);
              v34 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v20));
              v22 = (DLWLogger *)objc_msgSend(v33, "initWithDestinationAddress:networkPrefixLength:", v17, v34);
              objc_release(v34);
              objc_msgSend(v41, "addObject:", v22);
              if ( byte_100804E10 == 1 )
              {
                v35 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
                -[DLWLogger log:format:](v35, "log:format:", 3, CFSTR("tunnel network ipv6 %@ route => %@"), v39, v14);
                v25 = v35;
                goto LABEL_22;
              }
LABEL_52:
              objc_release(v22);
              goto LABEL_53;
            }
            goto LABEL_50;
          }
        }
        if ( byte_100804E10 == 1 )
        {
          v22 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](
            v22,
            "log:format:",
            3,
            CFSTR("tunnel network skip tailscale excluded route => %@"),
            v14);
          goto LABEL_52;
        }
LABEL_53:
        objc_release(v17);
LABEL_54:
        objc_release(v15);
        v13 = (char *)v13 + 1;
      }
      while ( v10 != v13 );
      v36 = objc_msgSend(v8, "countByEnumeratingWithState:objects:count:", &v44, v53, 16);
      v10 = v36;
    }
    while ( v36 );
  }
  objc_release(v8);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v41);
}