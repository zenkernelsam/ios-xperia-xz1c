// -[DLWRuleManager setupCidrs] @ 0x10008816c
void __cdecl -[DLWRuleManager setupCidrs](DLWRuleManager *self, SEL a2)
{
  id v3; // x26
  __int64 v4; // x0
  id v5; // x0
  void *i; // x21
  __int64 v7; // x2
  id v8; // x22
  void *v9; // x24
  void *v10; // x23
  void *v11; // x0
  void *v12; // x24
  __int64 v13; // x20
  void *j; // x28
  void *v15; // x25
  void *v16; // x26
  void *v17; // x25
  signed int v18; // w27
  __int64 v19; // x0
  void *v20; // x0
  void *v21; // x22
  __int64 v22; // x21
  void *k; // x20
  void *v24; // x23
  void *v25; // x24
  void *v26; // x23
  signed int v27; // w25
  id obj; // [xsp+8h] [xbp-308h]
  id obja; // [xsp+8h] [xbp-308h]
  __int64 v30; // [xsp+10h] [xbp-300h]
  void *v31; // [xsp+18h] [xbp-2F8h]
  __int128 v32; // [xsp+20h] [xbp-2F0h] BYREF
  __int128 v33; // [xsp+30h] [xbp-2E0h]
  __int128 v34; // [xsp+40h] [xbp-2D0h]
  __int128 v35; // [xsp+50h] [xbp-2C0h]
  __int128 v36; // [xsp+60h] [xbp-2B0h] BYREF
  __int128 v37; // [xsp+70h] [xbp-2A0h]
  __int128 v38; // [xsp+80h] [xbp-290h]
  __int128 v39; // [xsp+90h] [xbp-280h]
  __int128 v40; // [xsp+A0h] [xbp-270h] BYREF
  __int128 v41; // [xsp+B0h] [xbp-260h]
  __int128 v42; // [xsp+C0h] [xbp-250h]
  __int128 v43; // [xsp+D0h] [xbp-240h]
  void **v44; // [xsp+E8h] [xbp-228h]
  __int64 v45; // [xsp+F0h] [xbp-220h]
  __int64 (__fastcall *v46)(int, id); // [xsp+F8h] [xbp-218h]
  void *v47; // [xsp+100h] [xbp-210h]
  id v48; // [xsp+108h] [xbp-208h]
  DLWRuleManager *v49; // [xsp+110h] [xbp-200h]
  int v50; // [xsp+11Ch] [xbp-1F4h] BYREF
  _BYTE v51[128]; // [xsp+120h] [xbp-1F0h] BYREF
  _BYTE v52[128]; // [xsp+1A0h] [xbp-170h] BYREF
  _BYTE v53[128]; // [xsp+220h] [xbp-F0h] BYREF
  _QWORD v54[2]; // [xsp+2A0h] [xbp-70h] BYREF

  -[DLWRuleManager resetCidrs](self, "resetCidrs");
  v50 = 0;
  v54[0] = 0;
  v54[1] = 0;
  sub_10014DFA0(&self->ipv4set, &v50, 32, 4294836262LL);
  sub_10014DFA0(&self->ipv6set, v54, 128, 4294836262LL);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager objectForKey:](self, "objectForKey:", CFSTR("cidrs")));
  if ( v3 )
  {
    v4 = objc_opt_class(&OBJC_CLASS___NSDictionary);
    if ( (objc_opt_isKindOfClass(v3, v4) & 1) != 0 )
    {
      v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("sections")));
      v40 = 0u;
      v41 = 0u;
      v42 = 0u;
      v43 = 0u;
      obj = v5;
      v31 = objc_msgSend(v5, "countByEnumeratingWithState:objects:count:", &v40, v53, 16);
      if ( v31 )
      {
        v30 = *(_QWORD *)v41;
        do
        {
          for ( i = 0; i != v31; i = (char *)i + 1 )
          {
            if ( *(_QWORD *)v41 != v30 )
              objc_enumerationMutation(obj);
            v7 = *(_QWORD *)(*((_QWORD *)&v40 + 1) + 8LL * (_QWORD)i);
            v36 = 0u;
            v37 = 0u;
            v38 = 0u;
            v39 = 0u;
            v8 = v3;
            v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", v7));
            v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "reverseObjectEnumerator"));
            objc_release(v9);
            v11 = objc_msgSend(v10, "countByEnumeratingWithState:objects:count:", &v36, v52, 16);
            if ( v11 )
            {
              v12 = v11;
              v13 = *(_QWORD *)v37;
              do
              {
                for ( j = 0; j != v12; j = (char *)j + 1 )
                {
                  if ( *(_QWORD *)v37 != v13 )
                    objc_enumerationMutation(v10);
                  v15 = *(void **)(*((_QWORD *)&v36 + 1) + 8LL * (_QWORD)j);
                  v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "firstObject"));
                  v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "lastObject"));
                  v18 = (unsigned int)objc_msgSend(v17, "intValue");
                  objc_release(v17);
                  -[DLWRuleManager parseCidr:policy:](self, "parseCidr:policy:", v16, v18);
                  objc_release(v16);
                }
                v12 = objc_msgSend(v10, "countByEnumeratingWithState:objects:count:", &v36, v52, 16);
              }
              while ( v12 );
            }
            objc_release(v10);
            v3 = v8;
          }
          v31 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v40, v53, 16);
        }
        while ( v31 );
      }
LABEL_28:
      objc_release(obj);
      goto LABEL_29;
    }
    v19 = objc_opt_class(&OBJC_CLASS___NSArray);
    if ( (objc_opt_isKindOfClass(v3, v19) & 1) != 0 )
    {
      v34 = 0u;
      v35 = 0u;
      v32 = 0u;
      v33 = 0u;
      obj = objc_retain(v3);
      v20 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v32, v51, 16);
      if ( v20 )
      {
        v21 = v20;
        v22 = *(_QWORD *)v33;
        do
        {
          for ( k = 0; k != v21; k = (char *)k + 1 )
          {
            if ( *(_QWORD *)v33 != v22 )
              objc_enumerationMutation(obj);
            v24 = *(void **)(*((_QWORD *)&v32 + 1) + 8LL * (_QWORD)k);
            v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v24, "firstObject"));
            v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v24, "lastObject"));
            v27 = (unsigned int)objc_msgSend(v26, "intValue");
            objc_release(v26);
            -[DLWRuleManager parseCidr:policy:](self, "parseCidr:policy:", v25, v27);
            objc_release(v25);
          }
          v21 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v32, v51, 16);
        }
        while ( v21 );
      }
      goto LABEL_28;
    }
  }
  else if ( -[DLWRuleManager hasIPCIDRTable](self, "hasIPCIDRTable") )
  {
    v44 = _NSConcreteStackBlock;
    v45 = 3254779904LL;
    v46 = sub_100088570;
    v47 = &unk_10071A0F8;
    v48 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager fileName](self, "fileName"));
    v49 = self;
    obja = objc_retain(v48);
    -[DLWRuleManager queryWithName:block:](self, "queryWithName:block:");
    objc_release(v48);
    objc_release(obja);
  }
LABEL_29:
  objc_release(v3);
}
