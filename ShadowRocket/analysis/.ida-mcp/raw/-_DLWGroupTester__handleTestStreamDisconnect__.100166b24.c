// -[DLWGroupTester _handleTestStreamDisconnect:] @ 0x100166b24
bool __cdecl -[DLWGroupTester _handleTestStreamDisconnect:](DLWGroupTester *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableDictionary *v5; // x21
  void *v6; // x22
  void *v7; // x23
  NSMutableDictionary *v8; // x21
  void *v9; // x22
  NSMutableDictionary *v10; // x21
  void *v11; // x22
  void *v12; // x21
  DLWGroupTesterResult *v13; // x22
  double v14; // d0
  double v15; // d8
  double v16; // d0
  DLWGroupTesterResult *v17; // x22
  void *v18; // x23
  void *v19; // x23
  void *v20; // x24
  void *v21; // x23
  void *v22; // x24
  NSMutableDictionary *v23; // x23
  NSMutableDictionary *v24; // x23
  NSString *v25; // x24
  DLWFallbackTestContext *v26; // x24
  id v27; // x23
  void *v28; // x0
  void *v29; // x24
  __int64 v30; // x27
  void *i; // x28
  __int64 v32; // x25
  NSMutableDictionary *v33; // x26
  DLWLogger *v34; // x23
  id v35; // x24
  void *v36; // x25
  __int64 v37; // d0
  __int64 v38; // d8
  __int64 v39; // d0
  __int64 v40; // d9
  __int64 v41; // d0
  double v42; // d0
  double v43; // d0
  double v44; // d8
  double v45; // d0
  double v46; // d0
  NSMutableArray *v47; // x23
  DLWPolicyGroup *v48; // x24
  unsigned __int8 v49; // w25
  __int64 v50; // x24
  bool v51; // w22
  DLWLogger *v53; // x22
  id v54; // x23
  void *v55; // x24
  DLWPolicyGroup *v56; // x22
  unsigned __int8 v57; // w23
  void *v58; // x22
  void *v59; // x23
  NSMutableArray *v60; // x22
  void *v61; // x23
  void *v62; // x22
  void *v63; // x23
  void *v64; // x22
  DLWGroupTesterResult *v65; // x23
  NSMutableArray *v66; // x22
  DLWGroupTesterResult *v67; // x0
  NSMutableArray *v68; // x22
  void *v69; // x23
  NSMutableDictionary *v70; // x23
  void *v71; // x24
  DLWLogger *v72; // x23
  id v73; // x24
  void *v74; // x25
  __int128 v75; // [xsp+30h] [xbp-130h] BYREF
  __int128 v76; // [xsp+40h] [xbp-120h]
  __int128 v77; // [xsp+50h] [xbp-110h]
  __int128 v78; // [xsp+60h] [xbp-100h]
  _BYTE v79[128]; // [xsp+70h] [xbp-F0h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester waitCloseStreams](self, "waitCloseStreams"));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
  v7 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKey:](v5, "objectForKey:", v6));
  objc_release(v7);
  objc_release(v6);
  objc_release(v5);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester waitCloseStreams](self, "waitCloseStreams"));
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
    -[NSMutableDictionary removeObjectForKey:](v8, "removeObjectForKey:", v9);
    objc_release(v9);
    objc_release(v8);
    if ( (-[DLWGroupTester flags](self, "flags") & 1) == 0 )
      goto LABEL_25;
    goto LABEL_24;
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester streams](self, "streams"));
  v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
  -[NSMutableDictionary removeObjectForKey:](v10, "removeObjectForKey:", v11);
  objc_release(v11);
  objc_release(v10);
  if ( (-[DLWGroupTester flags](self, "flags") & 1) != 0 )
  {
LABEL_24:
    -[DLWGroupTester _finishCleanupIfNeeded](self, "_finishCleanupIfNeeded");
LABEL_25:
    v51 = 0;
    goto LABEL_26;
  }
  v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "server"));
  if ( ((unsigned int)objc_msgSend(v4, "isSuccessful") & 1) != 0 )
  {
    v13 = objc_alloc(&OBJC_CLASS___DLWGroupTesterResult);
    objc_msgSend(v4, "connectTime");
    v15 = v14;
    objc_msgSend(v4, "responseTime");
    v17 = -[DLWGroupTesterResult initWithConnectTime:responseTime:](v13, "initWithConnectTime:responseTime:", v15, v16);
    v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "uuid"));
    -[DLWGroupTesterResult setUuid:](v17, "setUuid:", v18);
    objc_release(v18);
    v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "title"));
    v20 = objc_msgSend(v19, "length");
    objc_release(v19);
    if ( v20 )
    {
      v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "title"));
      v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v21, "uppercaseString"));
      objc_release(v21);
      -[DLWGroupTesterResult setTitle:](v17, "setTitle:", v22);
      v23 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester times](self, "times"));
      -[NSMutableDictionary setObject:forKeyedSubscript:](v23, "setObject:forKeyedSubscript:", v17, v22);
      objc_release(v23);
      objc_release(v22);
    }
    v24 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester times](self, "times"));
    v25 = objc_retainAutoreleasedReturnValue(-[DLWGroupTesterResult uuid](v17, "uuid"));
    -[NSMutableDictionary setObject:forKeyedSubscript:](v24, "setObject:forKeyedSubscript:", v17, v25);
    objc_release(v25);
    objc_release(v24);
    v77 = 0u;
    v78 = 0u;
    v75 = 0u;
    v76 = 0u;
    v26 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester fallbackTestContext](self, "fallbackTestContext"));
    v27 = objc_retainAutoreleasedReturnValue(-[DLWFallbackTestContext itemsForServer:](v26, "itemsForServer:", v12));
    objc_release(v26);
    v28 = objc_msgSend(v27, "countByEnumeratingWithState:objects:count:", &v75, v79, 16);
    if ( v28 )
    {
      v29 = v28;
      v30 = *(_QWORD *)v76;
      do
      {
        for ( i = 0; i != v29; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v76 != v30 )
            objc_enumerationMutation(v27);
          v32 = *(_QWORD *)(*((_QWORD *)&v75 + 1) + 8LL * (_QWORD)i);
          v33 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester times](self, "times"));
          -[NSMutableDictionary setObject:forKeyedSubscript:](v33, "setObject:forKeyedSubscript:", v17, v32);
          objc_release(v33);
        }
        v29 = objc_msgSend(v27, "countByEnumeratingWithState:objects:count:", &v75, v79, 16);
      }
      while ( v29 );
    }
    objc_release(v27);
    if ( byte_100804E10 == 1 )
    {
      v34 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v35 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester logDescription](self, "logDescription"));
      v36 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "localizedDescription"));
      -[DLWGroupTesterResult tcpTime](v17, "tcpTime");
      v38 = v37;
      -[DLWGroupTesterResult ttfbTime](v17, "ttfbTime");
      v40 = v39;
      -[DLWGroupTesterResult score](v17, "score");
      -[DLWLogger log:format:](
        v34,
        "log:format:",
        3,
        CFSTR("group tester <%@> success server => %@ connect time => %f ms, response time => %f ms, score => %f"),
        v35,
        v36,
        v38,
        v40,
        v41);
      objc_release(v36);
      objc_release(v35);
      objc_release(v34);
    }
    -[DLWGroupTester currentMinTime](self, "currentMinTime");
    if ( v42 != 0.0 )
    {
      -[DLWGroupTesterResult totalTime](v17, "totalTime");
      v44 = v43;
      -[DLWGroupTester currentMinTime](self, "currentMinTime");
      if ( v44 >= v45 )
      {
        v50 = 1;
LABEL_38:
        -[DLWGroupTester _applyInterimResultIfNeeded:notifyProxy:](
          self,
          "_applyInterimResultIfNeeded:notifyProxy:",
          v17,
          v50);
        v67 = v17;
        goto LABEL_39;
      }
    }
    -[DLWGroupTester currentMinTime](self, "currentMinTime");
    if ( v46 != 0.0 )
      goto LABEL_23;
    v47 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester servers](self, "servers"));
    if ( -[NSMutableArray count](v47, "count") && -[DLWGroupTester isProxyPolicy](self, "isProxyPolicy") )
    {
      v48 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester policyGroup](self, "policyGroup"));
      v49 = -[DLWPolicyGroup isFallback](v48, "isFallback");
      objc_release(v48);
      objc_release(v47);
      if ( (v49 & 1) != 0 )
      {
LABEL_23:
        v50 = 1;
LABEL_37:
        -[DLWGroupTesterResult totalTime](v17, "totalTime");
        -[DLWGroupTester setCurrentMinTime:](self, "setCurrentMinTime:");
        goto LABEL_38;
      }
      if ( byte_100804E10 == 1 )
      {
        v72 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v73 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester logDescription](self, "logDescription"));
        v74 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "localizedDescription"));
        -[DLWLogger log:format:](v72, "log:format:", 3, CFSTR("group tester <%@> send proxy server => %@"), v73, v74);
        objc_release(v74);
        objc_release(v73);
        objc_release(v72);
      }
      v47 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "uuid"));
      sub_100167310();
      v50 = 0;
    }
    else
    {
      v50 = 1;
    }
    objc_release(v47);
    goto LABEL_37;
  }
  if ( byte_100804E10 == 1 )
  {
    v53 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v54 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester logDescription](self, "logDescription"));
    v55 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "localizedDescription"));
    -[DLWLogger log:format:](v53, "log:format:", 3, CFSTR("group tester <%@> fail server => %@"), v54, v55);
    objc_release(v55);
    objc_release(v54);
    objc_release(v53);
  }
  v56 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester policyGroup](self, "policyGroup"));
  v57 = -[DLWPolicyGroup isFallback](v56, "isFallback");
  objc_release(v56);
  if ( (v57 & 1) != 0 )
    goto LABEL_40;
  v58 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "uuid"));
  v59 = objc_msgSend(v58, "length");
  objc_release(v58);
  if ( v59 )
  {
    v60 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](self, "items"));
    v61 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "uuid"));
    -[NSMutableArray removeObject:](v60, "removeObject:", v61);
    objc_release(v61);
    objc_release(v60);
  }
  v62 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "title"));
  v63 = objc_msgSend(v62, "length");
  objc_release(v62);
  if ( !v63 )
    goto LABEL_40;
  v64 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "title"));
  v65 = objc_retainAutoreleasedReturnValue(objc_msgSend(v64, "uppercaseString"));
  objc_release(v64);
  v66 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](self, "items"));
  -[NSMutableArray removeObject:](v66, "removeObject:", v65);
  objc_release(v66);
  v67 = v65;
LABEL_39:
  objc_release(v67);
LABEL_40:
  v68 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester servers](self, "servers"));
  v69 = -[NSMutableArray count](v68, "count");
  objc_release(v68);
  v51 = v69 != 0;
  if ( !v69 )
  {
    v70 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester streams](self, "streams"));
    v71 = -[NSMutableDictionary count](v70, "count");
    objc_release(v70);
    if ( !v71 )
      -[DLWGroupTester _finishTesting](self, "_finishTesting");
  }
  objc_release(v12);
LABEL_26:
  objc_release(v4);
  return v51;
}
