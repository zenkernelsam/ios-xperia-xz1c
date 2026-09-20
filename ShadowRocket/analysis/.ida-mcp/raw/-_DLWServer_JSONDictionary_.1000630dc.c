// -[DLWServer JSONDictionary] @ 0x1000630dc
id __cdecl -[DLWServer JSONDictionary](DLWServer *self, SEL a2)
{
  NSString *v3; // x20
  NSUUID *v4; // x20
  NSString *v5; // x21
  void *v6; // x20
  id v7; // x21
  void *v8; // x0
  char **v9; // x25
  void *v10; // x23
  __int64 v11; // x24
  void *v12; // x22
  void *v13; // x26
  __CFString *v14; // x28
  __int64 v15; // x0
  char isKindOfClass; // w0
  char *v17; // x27
  void *v18; // x0
  id v19; // x27
  __CFString *v20; // x0
  char **v21; // x21
  __CFString *v22; // x25
  const __CFString *v23; // x27
  __int64 v24; // x0
  __int64 v25; // x0
  void *v26; // x0
  const __CFString *v27; // x2
  __int64 v28; // x0
  void *v29; // x0
  void *v30; // x19
  id v32; // [xsp+8h] [xbp-128h]
  __int128 v33; // [xsp+10h] [xbp-120h] BYREF
  __int128 v34; // [xsp+20h] [xbp-110h]
  __int128 v35; // [xsp+30h] [xbp-100h]
  __int128 v36; // [xsp+40h] [xbp-F0h]
  _BYTE v37[128]; // [xsp+50h] [xbp-E0h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](self, "uuid"));
  objc_release(v3);
  if ( !v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(+[NSUUID UUID](&OBJC_CLASS___NSUUID, "UUID"));
    v5 = objc_retainAutoreleasedReturnValue(-[NSUUID UUIDString](v4, "UUIDString"));
    -[DLWServer setUuid:](self, "setUuid:", v5);
    objc_release(v5);
    objc_release(v4);
  }
  v6 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
  v33 = 0u;
  v34 = 0u;
  v35 = 0u;
  v36 = 0u;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServer properties](self, "properties"));
  v8 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v33, v37, 16);
  v9 = &selRef_udpTransportReadData_state_;
  if ( v8 )
  {
    v10 = v8;
    v11 = *(_QWORD *)v34;
    v32 = v7;
    do
    {
      v12 = 0;
      do
      {
        if ( *(_QWORD *)v34 != v11 )
          objc_enumerationMutation(v7);
        v13 = *(void **)(*((_QWORD *)&v33 + 1) + 8LL * (_QWORD)v12);
        v14 = objc_retainAutoreleasedReturnValue(-[DLWServer valueForKey:](self, "valueForKey:", v13));
        if ( ((unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("updated")) & 1) != 0
          || (unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("created")) )
        {
          v15 = objc_opt_class(&OBJC_CLASS___NSDate);
          isKindOfClass = objc_opt_isKindOfClass(v14, v15);
          v17 = v9[326];
          if ( (isKindOfClass & 1) != 0 )
          {
            -[__CFString timeIntervalSince1970](v14, "timeIntervalSince1970");
            v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "numberWithDouble:"));
          }
          else
          {
            v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9[326], "numberWithInt:", 0));
          }
          v19 = v18;
LABEL_14:
          objc_msgSend(v6, "setObject:forKey:", v19, v13);
LABEL_15:
          objc_release(v19);
          goto LABEL_16;
        }
        if ( v14 )
        {
          if ( (unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("cert")) && -[__CFString length](v14, "length") )
          {
            if ( -[DLWServer supportsCert](self, "supportsCert") )
            {
              v20 = (__CFString *)objc_retainAutoreleasedReturnValue(+[DLWCert stringFromSubject:](&OBJC_CLASS___DLWCert, "stringFromSubject:", v14));
              v21 = v9;
              v22 = v20;
              if ( !v20 )
                v20 = &stru_100735290;
              v23 = objc_retain(v20);
              objc_release(v14);
              v14 = v22;
              v9 = v21;
              v7 = v32;
            }
            else
            {
              v23 = &stru_100735290;
            }
            objc_release(v14);
            v14 = (__CFString *)v23;
          }
          v24 = objc_opt_class(&OBJC_CLASS___NSString);
          if ( (objc_opt_isKindOfClass(v14, v24) & 1) != 0 )
          {
            if ( !(unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("link"))
              || -[DLWServer isSubscribe](self, "isSubscribe") )
            {
              goto LABEL_42;
            }
          }
          else
          {
            v25 = objc_opt_class(v9[326]);
            if ( (objc_opt_isKindOfClass(v14, v25) & 1) != 0 )
            {
              if ( (unsigned int)-[__CFString intValue](v14, "intValue") )
                goto LABEL_42;
            }
            else
            {
              if ( (unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("obfsParam")) )
              {
                if ( (unsigned int)-[__CFString isEqualToString:](v14, "isEqualToString:", CFSTR("{}")) )
                {
                  v26 = v6;
                  v27 = &stru_100735290;
                }
                else
                {
LABEL_42:
                  v26 = v6;
                  v27 = v14;
                }
                objc_msgSend(v26, "setObject:forKeyedSubscript:", v27, v13);
                goto LABEL_16;
              }
              if ( !(unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("pluginParam")) )
                goto LABEL_42;
              v28 = objc_opt_class(&OBJC_CLASS___NSDictionary);
              if ( (objc_opt_isKindOfClass(v14, v28) & 1) != 0 && -[__CFString count](v14, "count") )
              {
                v19 = objc_retainAutoreleasedReturnValue(-[DLWServer smallestPluginParam](self, "smallestPluginParam"));
                if ( !objc_msgSend(v19, "count") )
                  goto LABEL_15;
                goto LABEL_14;
              }
            }
          }
        }
LABEL_16:
        objc_release(v14);
        v12 = (char *)v12 + 1;
      }
      while ( v10 != v12 );
      v29 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v33, v37, 16);
      v10 = v29;
    }
    while ( v29 );
  }
  objc_release(v7);
  v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9[326], "numberWithUnsignedInt:", -[DLWServer udp](self, "udp")));
  objc_msgSend(v6, "setObject:forKeyedSubscript:", v30, CFSTR("udp"));
  objc_release(v30);
  return objc_autoreleaseReturnValue(v6);
}
