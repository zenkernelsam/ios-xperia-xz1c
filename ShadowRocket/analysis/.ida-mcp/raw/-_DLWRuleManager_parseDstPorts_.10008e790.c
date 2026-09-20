// -[DLWRuleManager parseDstPorts] @ 0x10008e790
void __cdecl -[DLWRuleManager parseDstPorts](DLWRuleManager *self, SEL a2)
{
  id v3; // x19
  __int64 v4; // x0
  DLWIntervalMap *v5; // x21
  void *v6; // x0
  void *v7; // x28
  __int64 v8; // x23
  void *v9; // x22
  void *v10; // x27
  void *v11; // x26
  void *v12; // x25
  __int64 v13; // x0
  DLWIntervalMap *v14; // x26
  DLWIntervalMap *v15; // x27
  void *v16; // x28
  unsigned __int16 v17; // w19
  void *v18; // x24
  void *v19; // x0
  __int64 v20; // x0
  unsigned __int16 v21; // w0
  void *v22; // x0
  void *v23; // x27
  __int64 v24; // x28
  void *i; // x23
  void *v26; // x19
  DLWIntervalMap *v27; // x24
  id v28; // [xsp+0h] [xbp-200h]
  __int64 v29; // [xsp+8h] [xbp-1F8h]
  void *v30; // [xsp+10h] [xbp-1F0h]
  id obj; // [xsp+18h] [xbp-1E8h]
  __int128 v32; // [xsp+20h] [xbp-1E0h] BYREF
  __int128 v33; // [xsp+30h] [xbp-1D0h]
  __int128 v34; // [xsp+40h] [xbp-1C0h]
  __int128 v35; // [xsp+50h] [xbp-1B0h]
  __int128 v36; // [xsp+60h] [xbp-1A0h] BYREF
  __int128 v37; // [xsp+70h] [xbp-190h]
  __int128 v38; // [xsp+80h] [xbp-180h]
  __int128 v39; // [xsp+90h] [xbp-170h]
  _BYTE v40[128]; // [xsp+A0h] [xbp-160h] BYREF
  _BYTE v41[128]; // [xsp+120h] [xbp-E0h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager objectForKey:](self, "objectForKey:", CFSTR("dst-ports")));
  if ( !v3
    || (v4 = objc_opt_class(&OBJC_CLASS___NSDictionary), (objc_opt_isKindOfClass(v3, v4) & 1) == 0)
    || !objc_msgSend(v3, "count") )
  {
    -[DLWRuleManager setDstPortMap:](self, "setDstPortMap:", 0);
    goto LABEL_31;
  }
  v5 = objc_alloc_init(&OBJC_CLASS___DLWIntervalMap);
  -[DLWRuleManager setDstPortMap:](self, "setDstPortMap:", v5);
  objc_release(v5);
  v38 = 0u;
  v39 = 0u;
  v36 = 0u;
  v37 = 0u;
  v28 = v3;
  obj = objc_retain(v3);
  v6 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v36, v41, 16);
  if ( !v6 )
    goto LABEL_29;
  v7 = v6;
  v8 = *(_QWORD *)v37;
  v29 = *(_QWORD *)v37;
  do
  {
    v9 = 0;
    v30 = v7;
    do
    {
      if ( *(_QWORD *)v37 != v8 )
        objc_enumerationMutation(obj);
      v10 = *(void **)(*((_QWORD *)&v36 + 1) + 8LL * (_QWORD)v9);
      v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(obj, "objectForKeyedSubscript:", v10, v28));
      v12 = objc_msgSend(v11, "longLongValue");
      objc_release(v11);
      v13 = objc_opt_class(&OBJC_CLASS___NSString);
      if ( (objc_opt_isKindOfClass(v10, v13) & 1) != 0 )
      {
        if ( (unsigned int)objc_msgSend(v10, "containsString:", CFSTR("-")) )
        {
          v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "componentsSeparatedByString:", CFSTR("-")));
          if ( -[DLWIntervalMap count](v14, "count") == (void *)2 )
          {
            v15 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager dstPortMap](self, "dstPortMap"));
            v16 = objc_retainAutoreleasedReturnValue(-[DLWIntervalMap objectAtIndexedSubscript:](v14, "objectAtIndexedSubscript:", 0));
            v17 = (unsigned __int16)objc_msgSend(v16, "intValue");
            v18 = objc_retainAutoreleasedReturnValue(-[DLWIntervalMap objectAtIndexedSubscript:](v14, "objectAtIndexedSubscript:", 1));
            -[DLWIntervalMap addMinPort:maxPort:value:](
              v15,
              "addMinPort:maxPort:value:",
              v17,
              (unsigned __int16)objc_msgSend(v18, "intValue"),
              v12);
            objc_release(v18);
            v19 = v16;
            v7 = v30;
            objc_release(v19);
            objc_release(v15);
          }
          goto LABEL_26;
        }
        if ( (unsigned int)objc_msgSend(v10, "containsString:", CFSTR("/")) )
        {
          v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "componentsSeparatedByString:", CFSTR("/")));
          v32 = 0u;
          v33 = 0u;
          v34 = 0u;
          v35 = 0u;
          v22 = -[DLWIntervalMap countByEnumeratingWithState:objects:count:](
                  v14,
                  "countByEnumeratingWithState:objects:count:",
                  &v32,
                  v40,
                  16);
          if ( v22 )
          {
            v23 = v22;
            v24 = *(_QWORD *)v33;
            do
            {
              for ( i = 0; i != v23; i = (char *)i + 1 )
              {
                if ( *(_QWORD *)v33 != v24 )
                  objc_enumerationMutation(v14);
                v26 = *(void **)(*((_QWORD *)&v32 + 1) + 8LL * (_QWORD)i);
                v27 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager dstPortMap](self, "dstPortMap"));
                -[DLWIntervalMap addPort:value:](
                  v27,
                  "addPort:value:",
                  (unsigned __int16)objc_msgSend(v26, "intValue"),
                  v12);
                objc_release(v27);
              }
              v23 = -[DLWIntervalMap countByEnumeratingWithState:objects:count:](
                      v14,
                      "countByEnumeratingWithState:objects:count:",
                      &v32,
                      v40,
                      16);
            }
            while ( v23 );
            v8 = v29;
            v7 = v30;
          }
          goto LABEL_26;
        }
        v14 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager dstPortMap](self, "dstPortMap"));
        v21 = (unsigned __int16)objc_msgSend(v10, "intValue");
      }
      else
      {
        v20 = objc_opt_class(&OBJC_CLASS___NSNumber);
        if ( (objc_opt_isKindOfClass(v10, v20) & 1) == 0 )
          goto LABEL_27;
        v14 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager dstPortMap](self, "dstPortMap"));
        v21 = (unsigned __int16)objc_msgSend(v10, "unsignedIntValue");
      }
      -[DLWIntervalMap addPort:value:](v14, "addPort:value:", v21, v12);
LABEL_26:
      objc_release(v14);
LABEL_27:
      v9 = (char *)v9 + 1;
    }
    while ( v9 != v7 );
    v7 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v36, v41, 16);
  }
  while ( v7 );
LABEL_29:
  objc_release(obj);
  v3 = v28;
LABEL_31:
  objc_release(v3);
}
