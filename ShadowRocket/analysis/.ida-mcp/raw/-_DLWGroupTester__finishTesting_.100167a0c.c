// -[DLWGroupTester _finishTesting] @ 0x100167a0c
void __cdecl -[DLWGroupTester _finishTesting](DLWGroupTester *self, SEL a2)
{
  DLWGroupTester *v2; // x21
  DLWGroup *v3; // x22
  DLWPolicyGroup *v4; // x0
  DLWPolicyGroup *v5; // x23
  NSMutableArray *v6; // x22
  void *v7; // x23
  __int64 v8; // x1
  id v9; // x25
  void *v10; // x0
  void *v11; // x26
  id v12; // x20
  __int64 v13; // x22
  __objc2_class **v14; // x23
  void *v15; // x24
  void *v16; // x28
  NSMutableDictionary *v17; // x19
  void *v18; // x27
  NSMutableDictionary *v19; // x19
  __int64 v20; // x26
  __objc2_class **v21; // x22
  DLWGroupTester *v22; // x23
  id v23; // x21
  id v24; // x25
  void *v25; // x20
  void *v26; // x0
  __int64 v27; // x0
  id v28; // x19
  NSMutableArray *v29; // x19
  void *v30; // x27
  id v31; // x0
  NSMutableArray *v32; // x19
  void *v33; // x19
  id v34; // x24
  const __CFString *v35; // x26
  void *v36; // x26
  NSMutableDictionary *v37; // x19
  void *v38; // x24
  id v39; // x19
  unsigned int v40; // w20
  void *v41; // x19
  void *v42; // x0
  void *v43; // x19
  void *v44; // x2
  DLWLogger *v45; // x19
  void *v46; // x25
  id v47; // x20
  NSString *v48; // x24
  void *v49; // x0
  int v50; // w19
  NSString *v51; // x19
  DLWLogger *v52; // x19
  id v53; // x20
  NSString *v54; // x27
  id v55; // x24
  NSString *v56; // x25
  NSMutableDictionary *v57; // x19
  id v58; // x28
  NSString *v59; // x20
  NSString *v60; // x0
  id v61; // x25
  NSString *v62; // x19
  NSUInteger v63; // x20
  NSMutableDictionary *v64; // x19
  NSString *v65; // x20
  void *v66; // x28
  DLWLogger *v67; // x25
  id v68; // x26
  void *v69; // x0
  void *v70; // x27
  void *v71; // x19
  void *v72; // x19
  NSMutableDictionary *v73; // x19
  DLWLogger *v74; // x19
  id v75; // x26
  id v76; // x20
  NSString *v77; // x25
  NSString *v78; // x21
  void *v79; // x0
  DLWPolicyGroup *v80; // [xsp+18h] [xbp-148h]
  DLWGroup *v81; // [xsp+20h] [xbp-140h]
  id v82; // [xsp+28h] [xbp-138h]
  void *v83; // [xsp+30h] [xbp-130h]
  id v84; // [xsp+38h] [xbp-128h]
  __int128 v85; // [xsp+40h] [xbp-120h] BYREF
  __int128 v86; // [xsp+50h] [xbp-110h]
  __int128 v87; // [xsp+60h] [xbp-100h]
  __int128 v88; // [xsp+70h] [xbp-F0h]
  _BYTE v89[128]; // [xsp+80h] [xbp-E0h] BYREF

  v2 = self;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester group](self, "group"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester policyGroup](v2, "policyGroup"));
  v5 = v4;
  if ( v4 && -[DLWPolicyGroup isFallback](v4, "isFallback") )
  {
    v80 = v5;
    v81 = v3;
    v6 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](v2, "items"));
    v7 = -[NSMutableArray copy](v6, "copy");
    objc_release(v6);
    v84 = (id)objc_opt_new(&OBJC_CLASS___NSMutableArray, v8);
    v85 = 0u;
    v86 = 0u;
    v87 = 0u;
    v88 = 0u;
    v9 = objc_retain(v7);
    v10 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v85, v89, 16);
    if ( v10 )
    {
      v11 = v10;
      v12 = 0;
      v82 = 0;
      v13 = *(_QWORD *)v86;
      v14 = &classRef_DLWBrookBackend;
      do
      {
        v15 = 0;
        v83 = v11;
        do
        {
          if ( *(_QWORD *)v86 != v13 )
            objc_enumerationMutation(v9);
          v16 = *(void **)(*((_QWORD *)&v85 + 1) + 8LL * (_QWORD)v15);
          v17 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester times](v2, "times"));
          v18 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v17, "objectForKeyedSubscript:", v16));
          objc_release(v17);
          if ( !v18 )
          {
            v19 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester times](v2, "times"));
            v20 = v13;
            v21 = v14;
            v22 = v2;
            v23 = v9;
            v24 = v12;
            v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "uppercaseString"));
            v18 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v19, "objectForKeyedSubscript:", v25));
            v26 = v25;
            v12 = v24;
            v9 = v23;
            v2 = v22;
            v14 = v21;
            v13 = v20;
            v11 = v83;
            objc_release(v26);
            objc_release(v19);
          }
          v27 = objc_opt_class(v14[150]);
          if ( (objc_opt_isKindOfClass(v18, v27) & 1) != 0 )
          {
            objc_msgSend(v84, "addObject:", v16);
            if ( !v12 )
            {
              v28 = objc_retain(v16);
              objc_release(v82);
              v12 = objc_retain(v18);
              v82 = v28;
            }
          }
          objc_release(v18);
          v15 = (char *)v15 + 1;
        }
        while ( v11 != v15 );
        v11 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v85, v89, 16);
      }
      while ( v11 );
    }
    else
    {
      v12 = 0;
      v82 = 0;
    }
    objc_release(v9);
    v32 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](v2, "items"));
    -[NSMutableArray setArray:](v32, "setArray:", v84);
    objc_release(v32);
    if ( v12 )
    {
      v33 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "uuid"));
      -[DLWGroupTester setLastServerId:](v2, "setLastServerId:", v33);
      objc_release(v33);
      v30 = v82;
      -[DLWGroupTester setLastPolicy:](v2, "setLastPolicy:", v82);
      v5 = v80;
      v3 = v81;
      if ( (byte_100804E10 & 1) == 0 )
      {
LABEL_39:
        objc_release(v84);
        objc_release(v9);
        v50 = 1;
        goto LABEL_40;
      }
      v34 = v12;
      v35 = CFSTR("group tester <%@> fallback first available policy => %@");
    }
    else
    {
      -[DLWGroupTester setLastServerId:](v2, "setLastServerId:", 0);
      v36 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "firstObject"));
      v5 = v80;
      v3 = v81;
      v30 = v82;
      if ( v36 )
      {
        -[DLWGroupTester setLastPolicy:](v2, "setLastPolicy:", v36);
      }
      else
      {
        v51 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester lastPolicy](v2, "lastPolicy"));
        -[DLWGroupTester setLastPolicy:](v2, "setLastPolicy:", v51);
        objc_release(v51);
      }
      objc_release(v36);
      if ( byte_100804E10 != 1 )
        goto LABEL_39;
      v34 = 0;
      v35 = CFSTR("group tester <%@> fallback no available policy => %@");
    }
    v52 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v53 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester logDescription](v2, "logDescription"));
    v54 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester lastPolicy](v2, "lastPolicy"));
    -[DLWLogger log:format:](v52, "log:format:", 3, v35, v53, v54);
    objc_release(v54);
    objc_release(v53);
    objc_release(v52);
    v30 = v82;
    v12 = v34;
    goto LABEL_39;
  }
  -[DLWGroupTester _sortUrlTestResultItems](v2, "_sortUrlTestResultItems");
  v29 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](v2, "items"));
  v30 = objc_retainAutoreleasedReturnValue(-[NSMutableArray firstObject](v29, "firstObject"));
  objc_release(v29);
  if ( !v30 )
  {
    if ( v5 )
      v31 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup selectedItem](v5, "selectedItem"));
    else
      v31 = objc_retainAutoreleasedReturnValue(-[DLWGroup selectedServerId](v3, "selectedServerId"));
    v30 = v31;
  }
  v37 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester times](v2, "times"));
  v38 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v37, "objectForKeyedSubscript:", v30));
  objc_release(v37);
  v39 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester currentKey](v2, "currentKey"));
  v40 = -[DLWGroupTester _needsUpdatePolicyWithWinner:currentKey:](
          v2,
          "_needsUpdatePolicyWithWinner:currentKey:",
          v38,
          v39);
  objc_release(v39);
  if ( v40 )
  {
    v41 = objc_retainAutoreleasedReturnValue(objc_msgSend(v38, "uuid"));
    -[DLWGroupTester setLastServerId:](v2, "setLastServerId:", v41);
    objc_release(v41);
    v42 = objc_retainAutoreleasedReturnValue(objc_msgSend(v38, "title"));
    v43 = v42;
    if ( v42 )
      v44 = v42;
    else
      v44 = v30;
    -[DLWGroupTester setLastPolicy:](v2, "setLastPolicy:", v44);
    objc_release(v43);
    v12 = v38;
    if ( byte_100804E10 == 1 )
    {
      v45 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v46 = v38;
      v47 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester logDescription](v2, "logDescription"));
      v48 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester lastPolicy](v2, "lastPolicy"));
      -[DLWLogger log:format:](v45, "log:format:", 3, CFSTR("group tester <%@> needs update policy => %@"), v47, v48);
      objc_release(v48);
      v49 = v47;
      v12 = v46;
      objc_release(v49);
      objc_release(v45);
    }
    v50 = 0;
  }
  else
  {
    v50 = 0;
    v12 = v38;
  }
LABEL_40:
  -[DLWGroupTester setCurrentMinTime:](v2, "setCurrentMinTime:", 0.0);
  -[DLWGroupTester setCurrentParallelCount:](v2, "setCurrentParallelCount:", 0);
  if ( v50 )
  {
    v55 = objc_retain(v12);
    if ( v55 )
      goto LABEL_49;
  }
  else
  {
    v56 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester lastPolicy](v2, "lastPolicy"));
    if ( -[NSString length](v56, "length") )
    {
      v57 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester times](v2, "times"));
      v58 = v12;
      v59 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester lastPolicy](v2, "lastPolicy"));
      v55 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v57, "objectForKeyedSubscript:", v59));
      v60 = v59;
      v12 = v58;
      objc_release(v60);
      objc_release(v57);
    }
    else
    {
      v55 = 0;
    }
    objc_release(v56);
    if ( v55 )
      goto LABEL_49;
  }
  v61 = v12;
  v62 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester lastServerId](v2, "lastServerId"));
  v63 = -[NSString length](v62, "length");
  objc_release(v62);
  if ( !v63 )
  {
    v55 = 0;
    v12 = v61;
    goto LABEL_57;
  }
  v64 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester times](v2, "times"));
  v65 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester lastServerId](v2, "lastServerId"));
  v55 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v64, "objectForKeyedSubscript:", v65));
  objc_release(v65);
  objc_release(v64);
  v12 = v61;
  if ( !v55 )
    goto LABEL_57;
LABEL_49:
  if ( -[DLWGroupTester isProxyPolicy](v2, "isProxyPolicy") )
  {
    if ( byte_100804E10 == 1 )
    {
      v66 = v30;
      v67 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v68 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester logDescription](v2, "logDescription"));
      v69 = objc_retainAutoreleasedReturnValue(objc_msgSend(v55, "title"));
      v70 = v69;
      if ( v69 )
      {
        -[DLWLogger log:format:](
          v67,
          "log:format:",
          3,
          CFSTR("group tester <%@> send final proxy server => %@"),
          v68,
          v69);
      }
      else
      {
        v71 = objc_retainAutoreleasedReturnValue(objc_msgSend(v55, "uuid"));
        -[DLWLogger log:format:](
          v67,
          "log:format:",
          3,
          CFSTR("group tester <%@> send final proxy server => %@"),
          v68,
          v71);
        objc_release(v71);
      }
      objc_release(v70);
      objc_release(v68);
      objc_release(v67);
      v30 = v66;
    }
    v72 = objc_retainAutoreleasedReturnValue(objc_msgSend(v55, "uuid"));
    sub_100167310();
    objc_release(v72);
  }
LABEL_57:
  v73 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester times](v2, "times"));
  -[NSMutableDictionary removeAllObjects](v73, "removeAllObjects");
  objc_release(v73);
  -[DLWGroupTester setFallbackTestContext:](v2, "setFallbackTestContext:", 0);
  if ( byte_100804E10 == 1 )
  {
    v74 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v75 = v12;
    v76 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester logDescription](v2, "logDescription"));
    v77 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester lastServerId](v2, "lastServerId"));
    v78 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester lastPolicy](v2, "lastPolicy"));
    -[DLWLogger log:format:](
      v74,
      "log:format:",
      3,
      CFSTR("group tester <%@> server id => %@ policy => %@"),
      v76,
      v77,
      v78);
    objc_release(v78);
    objc_release(v77);
    v79 = v76;
    v12 = v75;
    objc_release(v79);
    objc_release(v74);
  }
  objc_release(v55);
  objc_release(v12);
  objc_release(v30);
  objc_release(v5);
  objc_release(v3);
}
