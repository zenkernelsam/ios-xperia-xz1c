// -[DLWSceneManager lookupScene] @ 0x1000a1cf0
id __cdecl -[DLWSceneManager lookupScene](DLWSceneManager *self, SEL a2)
{
  NSMutableArray *v3; // x19
  id v4; // x20
  DLWInterfaceManager *v5; // x19
  DLWInterfaceManager *v6; // x19
  unsigned int v7; // w20
  DLWLogger *v8; // x19
  id v9; // x19
  void *v10; // x21
  __CFString *v11; // x24
  DLWInterfaceManager *v12; // x19
  __CFString *v13; // x21
  DLWLogger *v14; // x19
  DLWLogger *v15; // x19
  NSMutableArray *v16; // x26
  void *v17; // x0
  void *v18; // x27
  id v19; // x24
  id v20; // x23
  __int64 v21; // x28
  __int64 v22; // x25
  void *v23; // x21
  void *v24; // x22
  void *v25; // x19
  id v26; // x22
  id v27; // x21
  char v28; // w8
  __CFString *v30; // [xsp+10h] [xbp-140h]
  unsigned int v31; // [xsp+1Ch] [xbp-134h]
  id v32; // [xsp+20h] [xbp-130h]
  __CFString *v33; // [xsp+28h] [xbp-128h]
  __int128 v34; // [xsp+30h] [xbp-120h] BYREF
  __int128 v35; // [xsp+40h] [xbp-110h]
  __int128 v36; // [xsp+50h] [xbp-100h]
  __int128 v37; // [xsp+60h] [xbp-F0h]
  _BYTE v38[128]; // [xsp+70h] [xbp-E0h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWSceneManager scenes](self, "scenes"));
  v4 = -[NSMutableArray count](v3, "count");
  objc_release(v3);
  if ( !v4 )
    return objc_autoreleaseReturnValue(v4);
  v5 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
  v32 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager interfaceName](v5, "interfaceName"));
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
  v7 = -[DLWInterfaceManager isCellular](v6, "isCellular");
  objc_release(v6);
  if ( v7 )
  {
    if ( byte_100804E10 == 1 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v8, "log:format:", 3, CFSTR("scene manager lookup sence cellular"));
      objc_release(v8);
    }
    v9 = objc_alloc_init((Class)&OBJC_CLASS___CTTelephonyNetworkInfo);
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "dataServiceIdentifier"));
    if ( objc_msgSend(v10, "length") )
      v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "stringByReplacingOccurrencesOfString:withString:", CFSTR("0"), &stru_100735290));
    else
      v11 = CFSTR("0");
    objc_release(v10);
    v33 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("SIM:%@"), v11));
    objc_release(v11);
    objc_release(v9);
    v13 = 0;
    v31 = 0;
    goto LABEL_19;
  }
  v12 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
  v13 = (__CFString *)objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager ssid](v12, "ssid"));
  objc_release(v12);
  if ( !-[__CFString length](v13, "length") )
  {
    objc_release(v13);
    if ( byte_100804E10 == 1 )
    {
      v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v15, "log:format:", 3, CFSTR("scene manager lookup ssid failed and use fake ssid"));
      objc_release(v15);
    }
    v13 = CFSTR("FAKE-SSID");
    goto LABEL_17;
  }
  if ( byte_100804E10 == 1 )
  {
    v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v14, "log:format:", 3, CFSTR("scene manager lookup sence ssid => %@"), v13);
    objc_release(v14);
  }
  if ( v13 )
  {
LABEL_17:
    v31 = (unsigned int)-[__CFString isEqualToString:](v13, "isEqualToString:", CFSTR("FAKE-SSID"));
    goto LABEL_18;
  }
  v31 = 0;
LABEL_18:
  v33 = CFSTR("SIM:65535");
LABEL_19:
  v36 = 0u;
  v37 = 0u;
  v34 = 0u;
  v35 = 0u;
  v16 = objc_retainAutoreleasedReturnValue(-[DLWSceneManager scenes](self, "scenes"));
  v17 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
          v16,
          "countByEnumeratingWithState:objects:count:",
          &v34,
          v38,
          16);
  if ( v17 )
  {
    v18 = v17;
    v30 = v13;
    v19 = 0;
    v20 = 0;
    v21 = *(_QWORD *)v35;
LABEL_21:
    v22 = 0;
    while ( 1 )
    {
      if ( *(_QWORD *)v35 != v21 )
        objc_enumerationMutation(v16);
      v23 = *(void **)(*((_QWORD *)&v34 + 1) + 8 * v22);
      v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v23, "value"));
      v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v24, "lowercaseString"));
      objc_release(v24);
      if ( (v7 & 1) != 0 )
      {
        if ( ((unsigned int)objc_msgSend(v25, "isEqualToString:", CFSTR("cellular")) & 1) != 0
          || !objc_msgSend(v25, "caseInsensitiveCompare:", v33)
          || ((unsigned int)objc_msgSend(v25, "isEqualToString:", v32) & 1) != 0
          || ((unsigned int)objc_msgSend(v25, "isEqualToString:", CFSTR("5g")) & 1) != 0
          || ((unsigned int)objc_msgSend(v25, "isEqualToString:", CFSTR("4g")) & 1) != 0
          || ((unsigned int)objc_msgSend(v25, "isEqualToString:", CFSTR("3g")) & 1) != 0 )
        {
LABEL_49:
          v4 = objc_retain(v23);
          objc_release(v25);
          objc_release(v16);
          goto LABEL_50;
        }
      }
      else if ( v31 )
      {
        if ( !v19 )
          v19 = objc_retain(v23);
      }
      else
      {
        if ( !objc_msgSend(v25, "caseInsensitiveCompare:", v30) )
          goto LABEL_49;
        if ( ((unsigned int)objc_msgSend(v25, "isEqualToString:", CFSTR("wifi")) & 1) != 0
          || (unsigned int)objc_msgSend(v25, "isEqualToString:", CFSTR("wlan")) )
        {
          v26 = objc_retain(v23);
          objc_release(v19);
          v19 = v26;
        }
      }
      if ( (unsigned int)objc_msgSend(v25, "isEqualToString:", CFSTR("default")) )
      {
        v27 = objc_retain(v23);
        objc_release(v20);
        v20 = v27;
      }
      objc_release(v25);
      if ( v18 == (void *)++v22 )
      {
        v18 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
                v16,
                "countByEnumeratingWithState:objects:count:",
                &v34,
                v38,
                16);
        if ( v18 )
          goto LABEL_21;
        objc_release(v16);
        if ( v19 )
          v28 = v7;
        else
          v28 = 1;
        if ( (v28 & 1) != 0 )
        {
          v13 = v30;
          if ( !v20 )
            goto LABEL_52;
          v20 = objc_retain(v20);
          v4 = v20;
          goto LABEL_53;
        }
        v19 = objc_retain(v19);
        v4 = v19;
LABEL_50:
        v13 = v30;
        goto LABEL_53;
      }
    }
  }
  objc_release(v16);
  v20 = 0;
  v19 = 0;
LABEL_52:
  v4 = 0;
LABEL_53:
  objc_release(v33);
  objc_release(v32);
  objc_release(v13);
  objc_release(v19);
  objc_release(v20);
  return objc_autoreleaseReturnValue(v4);
}
