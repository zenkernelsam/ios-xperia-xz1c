// -[DLWRuleManager parseMitm] @ 0x10008da40
void __cdecl -[DLWRuleManager parseMitm](DLWRuleManager *self, SEL a2)
{
  __int64 v3; // x0
  void *v4; // x19
  void *v5; // x0
  void *v6; // x2
  void *v7; // x0
  void *v8; // x0
  void *v9; // x0
  DLWMitmItem *v10; // x20
  DLWMitmItem *v11; // x20
  void *v12; // x20
  void *v13; // x22
  __int64 v14; // x1
  void *v15; // x20
  DLWLogger *v16; // x20
  void *v17; // x21
  void *v18; // x26
  __int64 v19; // x19
  void *v20; // x25
  void *v21; // x20
  void *v22; // x22
  NSCharacterSet *v23; // x21
  void *v24; // x24
  NSData *v25; // x20
  DLWDomainTrie *v26; // x21
  void *v27; // x20
  char *v28; // x0
  char *v29; // x21
  void *v30; // x20
  void *v31; // x21
  void *v32; // x0
  DLWDomainTrie *v33; // x20
  DLWLogger *v34; // x20
  DLWLogger *v35; // x20
  DLWLogger *v36; // x20
  __int64 v37; // [xsp+0h] [xbp-1A0h]
  id v38; // [xsp+10h] [xbp-190h]
  id v39; // [xsp+18h] [xbp-188h]
  id v40; // [xsp+20h] [xbp-180h]
  id v41; // [xsp+28h] [xbp-178h]
  id v42; // [xsp+30h] [xbp-170h]
  id obj; // [xsp+38h] [xbp-168h]
  _QWORD v44[4]; // [xsp+40h] [xbp-160h] BYREF
  id v45; // [xsp+60h] [xbp-140h] BYREF
  id location; // [xsp+68h] [xbp-138h] BYREF
  __int128 v47; // [xsp+70h] [xbp-130h] BYREF
  __int128 v48; // [xsp+80h] [xbp-120h]
  __int128 v49; // [xsp+90h] [xbp-110h]
  __int128 v50; // [xsp+A0h] [xbp-100h]
  unsigned int v51; // [xsp+BCh] [xbp-E4h] BYREF
  _BYTE v52[128]; // [xsp+C0h] [xbp-E0h] BYREF

  -[DLWRuleManager setMitmTrie:](self, "setMitmTrie:", 0);
  -[DLWRuleManager setMitm:](self, "setMitm:", 0);
  -[DLWRuleManager setSkipServerCertVerify:](self, "setSkipServerCertVerify:", 0);
  v42 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager objectForKey:](self, "objectForKey:", CFSTR("mitm")));
  v3 = objc_opt_class(&OBJC_CLASS___NSDictionary);
  v4 = v42;
  if ( (objc_opt_isKindOfClass(v42, v3) & 1) != 0 && objc_msgSend(v42, "count") )
  {
    v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v42, "objectForKeyedSubscript:", CFSTR("skip-server-cert-verify")));
    v41 = v5;
    if ( v5 )
      v6 = objc_msgSend(v5, "isEqualToString:", CFSTR("true"));
    else
      v6 = 0;
    -[DLWRuleManager setSkipServerCertVerify:](self, "setSkipServerCertVerify:", v6);
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v42, "objectForKeyedSubscript:", CFSTR("enable")));
    v40 = v7;
    if ( !v7 || ((unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("true")) & 1) == 0 )
    {
      if ( byte_100804E10 == 1 )
      {
        v34 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v34, "log:format:", 2, CFSTR("rule manager mitm disable"));
        objc_release(v34);
      }
      goto LABEL_47;
    }
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v42, "objectForKeyedSubscript:", CFSTR("hostname")));
    v39 = v8;
    if ( !v8 || !objc_msgSend(v8, "length") )
    {
      if ( byte_100804E10 == 1 )
      {
        v35 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v35, "log:format:", 3, CFSTR("rule manager mitm no hostname"));
        objc_release(v35);
      }
      goto LABEL_46;
    }
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v42, "objectForKeyedSubscript:", CFSTR("ca-p12")));
    v38 = v9;
    if ( v9 && objc_msgSend(v9, "length") )
    {
      v10 = -[DLWMitmItem initWithConfig:](objc_alloc(&OBJC_CLASS___DLWMitmItem), "initWithConfig:", v42);
      -[DLWRuleManager setMitm:](self, "setMitm:", v10);
      objc_release(v10);
      v11 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager mitm](self, "mitm"));
      objc_release(v11);
      if ( v11 )
      {
        -[DLWRuleManager setMitmEnable:](self, "setMitmEnable:", 1);
        v51 = 0;
        v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v42, "objectForKeyedSubscript:", CFSTR("hostname")));
        v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "componentsSeparatedByString:", CFSTR(",")));
        objc_release(v12);
        v15 = (void *)objc_opt_new(&OBJC_CLASS___DLWDomainTrie, v14);
        -[DLWRuleManager setMitmTrie:](self, "setMitmTrie:", v15);
        objc_release(v15);
        if ( byte_100804E10 == 1 )
        {
          v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "logDescription"));
          -[DLWLogger log:format:](v16, "log:format:", 2, CFSTR("rule manager mitm hostname => %@"), v17);
          objc_release(v17);
          objc_release(v16);
        }
        v49 = 0u;
        v50 = 0u;
        v47 = 0u;
        v48 = 0u;
        obj = objc_retain(v13);
        v18 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v47, v52, 16);
        if ( v18 )
        {
          v19 = *(_QWORD *)v48;
          do
          {
            v20 = 0;
            do
            {
              if ( *(_QWORD *)v48 != v19 )
                objc_enumerationMutation(obj);
              v21 = *(void **)(*((_QWORD *)&v47 + 1) + 8LL * (_QWORD)v20);
              v22 = objc_autoreleasePoolPush();
              v23 = objc_retainAutoreleasedReturnValue(
                      +[NSCharacterSet whitespaceAndNewlineCharacterSet](
                        &OBJC_CLASS___NSCharacterSet,
                        "whitespaceAndNewlineCharacterSet"));
              v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v21, "stringByTrimmingCharactersInSet:", v23));
              objc_release(v23);
              if ( ((unsigned int)objc_msgSend(v24, "isEqualToString:", CFSTR("*")) & 1) != 0
                || (unsigned int)objc_msgSend(v24, "isEqualToString:", CFSTR(".*")) )
              {
                v51 = 29032449;
                v25 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v51, 4));
                v26 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager mitmTrie](self, "mitmTrie"));
                -[DLWDomainTrie insertDomain:data:](v26, "insertDomain:data:", v24, v25);
LABEL_23:
                objc_release(v26);
                objc_release(v25);
                goto LABEL_24;
              }
              if ( (unsigned __int64)objc_msgSend(v24, "length") >= 3
                && ((unsigned int)objc_msgSend(v24, "containsString:", CFSTR("/")) & 1) == 0 )
              {
                HIWORD(v51) = 443;
                if ( ((unsigned int)objc_msgSend(v24, "hasPrefix:", CFSTR("-")) & 1) != 0
                  || ((unsigned int)objc_msgSend(v24, "hasPrefix:", CFSTR("—")) & 1) != 0
                  || (unsigned int)objc_msgSend(v24, "hasPrefix:", CFSTR("–")) )
                {
                  LOWORD(v51) = 0;
                  v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v24, "substringFromIndex:", 1));
                  objc_release(v24);
                  v24 = v27;
                }
                else
                {
                  LOWORD(v51) = 1;
                }
                v28 = (char *)objc_msgSend(v24, "rangeOfString:", CFSTR(":"));
                v29 = v28;
                if ( v28 != (char *)0x7FFFFFFFFFFFFFFFLL )
                {
                  v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v24, "substringFromIndex:", v28 + 1));
                  HIWORD(v51) = (unsigned __int16)objc_msgSend(v30, "intValue");
                  v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(v24, "substringToIndex:", v29));
                  objc_release(v24);
                  objc_release(v30);
                  v24 = v31;
                }
                v25 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager mitmTrie](self, "mitmTrie"));
                v26 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v51));
                -[NSData insertDomain:data:head:](v25, "insertDomain:data:head:", v24, v26, (_WORD)v51 == 0);
                goto LABEL_23;
              }
LABEL_24:
              objc_release(v24);
              objc_autoreleasePoolPop(v22);
              v20 = (char *)v20 + 1;
            }
            while ( v18 != v20 );
            v32 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v47, v52, 16);
            v18 = v32;
          }
          while ( v32 );
        }
        objc_release(obj);
        v33 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager mitmTrie](self, "mitmTrie"));
        -[DLWDomainTrie cleanup](v33, "cleanup");
        objc_release(v33);
        objc_initWeak(&location, self);
        v44[0] = _NSConcreteStackBlock;
        v44[1] = 3254779904LL;
        v44[2] = sub_10008E1C4;
        v44[3] = &unk_10071A2C8;
        objc_copyWeak(&v45, &location);
        -[DLWRuleManager trustEvaluateAsyncWithBlock:](self, "trustEvaluateAsyncWithBlock:", v44);
        objc_destroyWeak(&v45);
        objc_destroyWeak(&location);
        objc_release(obj);
        goto LABEL_45;
      }
      if ( byte_100804E10 == 1 )
      {
        v36 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v36, "log:format:", 1, CFSTR("rule manager mitm config invalid => %@"), v42);
        goto LABEL_44;
      }
    }
    else if ( byte_100804E10 == 1 )
    {
      v36 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v36, "log:format:", 2, CFSTR("rule manager mitm no ca-p12"), v37);
LABEL_44:
      objc_release(v36);
    }
LABEL_45:
    objc_release(v38);
LABEL_46:
    objc_release(v39);
LABEL_47:
    objc_release(v40);
    objc_release(v41);
    v4 = v42;
  }
  objc_release(v4);
}
