// -[DLWServer createSudokuSettings] @ 0x100116f18
wa_crypto_settings_s *__cdecl -[DLWServer createSudokuSettings](DLWServer *self, SEL a2)
{
  id v3; // x20
  void *v4; // x0
  void *v5; // x22
  id v6; // x19
  NSString *v7; // x22
  id v8; // x23
  __CFString *v9; // x0
  __CFString *v10; // x24
  __CFString *v11; // x20
  void *v12; // x23
  __CFString *v13; // x0
  __CFString *v14; // x24
  __CFString *v15; // x22
  void *v16; // x23
  void *v17; // x24
  void *v18; // x25
  __int64 v19; // x0
  id v20; // x26
  void *v21; // x0
  void *v22; // x27
  __CFString *v23; // x19
  __int64 v24; // x20
  void *i; // x22
  id v26; // x28
  __int64 v27; // x0
  void *v28; // x0
  void *v29; // x27
  __int64 v30; // x20
  void *j; // x22
  id v32; // x28
  id v33; // x26
  void *v34; // x27
  wa_crypto_settings_s *v35; // x21
  void *v36; // x0
  __int64 v37; // x27
  unsigned __int64 v38; // x28
  void *v39; // x20
  __CFString *v40; // x19
  void *v41; // x20
  NSString *v42; // x28
  const char *v43; // x21
  void *v44; // x2
  _QWORD *v45; // x3
  void *v46; // x0
  __CFString *v48; // [xsp+10h] [xbp-9F0h]
  __CFString *v49; // [xsp+10h] [xbp-9F0h]
  id v50; // [xsp+18h] [xbp-9E8h]
  __int128 v51; // [xsp+20h] [xbp-9E0h] BYREF
  __int128 v52; // [xsp+30h] [xbp-9D0h]
  __int128 v53; // [xsp+40h] [xbp-9C0h]
  __int128 v54; // [xsp+50h] [xbp-9B0h]
  __int128 v55; // [xsp+60h] [xbp-9A0h] BYREF
  __int128 v56; // [xsp+70h] [xbp-990h]
  __int128 v57; // [xsp+80h] [xbp-980h]
  __int128 v58; // [xsp+90h] [xbp-970h]
  _QWORD v59[255]; // [xsp+A8h] [xbp-958h] BYREF
  _BYTE v60[128]; // [xsp+8A0h] [xbp-160h] BYREF
  _BYTE v61[128]; // [xsp+920h] [xbp-E0h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer obfsParams](self, "obfsParams"));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "options"));
  v5 = v4;
  if ( !v4 )
    v4 = (void *)__NSDictionary0__;
  v6 = objc_retain(v4);
  objc_release(v5);
  objc_release(v3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServer method](self, "method"));
  v8 = objc_retainAutoreleasedReturnValue((id)((__int64 (*)(void))sub_1001150B8)());
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "lowercaseString"));
  v10 = v9;
  if ( !v9 )
    v9 = CFSTR("chacha20-poly1305");
  v11 = objc_retain(v9);
  objc_release(v10);
  objc_release(v8);
  objc_release(v7);
  v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("table-type")));
  v13 = (__CFString *)objc_retainAutoreleasedReturnValue((id)((__int64 (*)(void))sub_1001150B8)());
  v14 = v13;
  if ( !v13 )
    v13 = CFSTR("prefer_entropy");
  v15 = objc_retain(v13);
  objc_release(v14);
  objc_release(v12);
  v16 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
  v17 = objc_retainAutoreleasedReturnValue(+[NSMutableSet set](&OBJC_CLASS___NSMutableSet, "set"));
  v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("custom-tables")));
  v19 = objc_opt_class(&OBJC_CLASS___NSArray);
  v50 = v6;
  if ( (objc_opt_isKindOfClass(v18, v19) & 1) != 0 )
  {
    v57 = 0u;
    v58 = 0u;
    v55 = 0u;
    v56 = 0u;
    v20 = objc_retain(v18);
    v21 = objc_msgSend(v20, "countByEnumeratingWithState:objects:count:", &v55, v61, 16);
    if ( v21 )
    {
      v22 = v21;
      v23 = v15;
      v48 = v11;
      v24 = *(_QWORD *)v56;
      do
      {
        for ( i = 0; i != v22; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v56 != v24 )
            objc_enumerationMutation(v20);
          v26 = objc_retainAutoreleasedReturnValue((id)sub_1001150B8(*(_QWORD *)(*((_QWORD *)&v55 + 1) + 8LL * (_QWORD)i)));
          if ( objc_msgSend(v26, "length") && ((unsigned int)objc_msgSend(v17, "containsObject:", v26) & 1) == 0 )
          {
            objc_msgSend(v17, "addObject:", v26);
            objc_msgSend(v16, "addObject:", v26);
          }
          objc_release(v26);
        }
        v22 = objc_msgSend(v20, "countByEnumeratingWithState:objects:count:", &v55, v61, 16);
      }
      while ( v22 );
LABEL_30:
      v15 = v23;
      v11 = v48;
      v6 = v50;
    }
  }
  else
  {
    v27 = objc_opt_class(&OBJC_CLASS___NSString);
    if ( (objc_opt_isKindOfClass(v18, v27) & 1) == 0 )
      goto LABEL_32;
    v53 = 0u;
    v54 = 0u;
    v51 = 0u;
    v52 = 0u;
    v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v18, "componentsSeparatedByString:", CFSTR(",")));
    v28 = objc_msgSend(v20, "countByEnumeratingWithState:objects:count:", &v51, v60, 16);
    if ( v28 )
    {
      v29 = v28;
      v23 = v15;
      v48 = v11;
      v30 = *(_QWORD *)v52;
      do
      {
        for ( j = 0; j != v29; j = (char *)j + 1 )
        {
          if ( *(_QWORD *)v52 != v30 )
            objc_enumerationMutation(v20);
          v32 = objc_retainAutoreleasedReturnValue((id)sub_1001150B8(*(_QWORD *)(*((_QWORD *)&v51 + 1) + 8LL * (_QWORD)j)));
          if ( objc_msgSend(v32, "length") && ((unsigned int)objc_msgSend(v17, "containsObject:", v32) & 1) == 0 )
          {
            objc_msgSend(v17, "addObject:", v32);
            objc_msgSend(v16, "addObject:", v32);
          }
          objc_release(v32);
        }
        v29 = objc_msgSend(v20, "countByEnumeratingWithState:objects:count:", &v51, v60, 16);
      }
      while ( v29 );
      goto LABEL_30;
    }
  }
  objc_release(v20);
LABEL_32:
  if ( objc_msgSend(v16, "count") )
  {
    v33 = 0;
  }
  else
  {
    v34 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("custom-table")));
    v33 = objc_retainAutoreleasedReturnValue((id)sub_1001150B8(v34));
    objc_release(v34);
  }
  if ( (unsigned __int64)objc_msgSend(v16, "count") <= 0xFF )
  {
    bzero(v59, 0x7F8u);
    v36 = objc_msgSend(v16, "count");
    if ( v36 )
    {
      v37 = (__int64)v36;
      if ( objc_msgSend(v16, "count") )
      {
        v49 = v11;
        v38 = 0;
        do
        {
          v39 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "objectAtIndexedSubscript:", v38));
          v59[v38] = objc_msgSend(objc_retainAutorelease(v39), "UTF8String");
          objc_release(v39);
          ++v38;
        }
        while ( v38 < (unsigned __int64)objc_msgSend(v16, "count") );
        v11 = v49;
      }
    }
    else if ( v33 )
    {
      v59[0] = objc_msgSend(objc_retainAutorelease(v33), "UTF8String");
      v37 = 1;
    }
    else
    {
      v37 = 0;
    }
    v40 = v11;
    v41 = -[__CFString UTF8String](objc_retainAutorelease(v11), "UTF8String");
    v42 = objc_retainAutoreleasedReturnValue(-[DLWServer password](self, "password"));
    v43 = -[NSString UTF8String](objc_retainAutorelease(v42), "UTF8String");
    v44 = -[__CFString UTF8String](objc_retainAutorelease(v15), "UTF8String");
    if ( v37 )
      v45 = v59;
    else
      v45 = 0;
    v46 = v41;
    v11 = v40;
    v35 = (wa_crypto_settings_s *)sub_1000EB050(v46, v43, v44, v45, v37);
    objc_release(v42);
    v6 = v50;
  }
  else
  {
    v35 = 0;
  }
  objc_release(v33);
  objc_release(v18);
  objc_release(v17);
  objc_release(v16);
  objc_release(v15);
  objc_release(v11);
  objc_release(v6);
  return v35;
}
