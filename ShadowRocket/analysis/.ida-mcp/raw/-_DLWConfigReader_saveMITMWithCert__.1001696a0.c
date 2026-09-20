// -[DLWConfigReader saveMITMWithCert:] @ 0x1001696a0
void __cdecl -[DLWConfigReader saveMITMWithCert:](DLWConfigReader *self, SEL a2, id a3)
{
  id v4; // x21
  __int64 v5; // x1
  void *v6; // x22
  id v7; // x21
  void *v8; // x0
  void *v9; // x24
  __int64 v10; // x28
  void *i; // x19
  void *v12; // x26
  void *v13; // x27
  void *v14; // x27
  void *v15; // x26
  id v16; // x20
  id v17; // [xsp+8h] [xbp-158h]
  _QWORD v18[4]; // [xsp+10h] [xbp-150h] BYREF
  id v19; // [xsp+30h] [xbp-130h]
  DLWConfigReader *v20; // [xsp+38h] [xbp-128h]
  __int128 v21; // [xsp+40h] [xbp-120h] BYREF
  __int128 v22; // [xsp+50h] [xbp-110h]
  __int128 v23; // [xsp+60h] [xbp-100h]
  __int128 v24; // [xsp+70h] [xbp-F0h]
  _BYTE v25[128]; // [xsp+80h] [xbp-E0h] BYREF

  v17 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader queryWithSection:](self, "queryWithSection:", CFSTR("MITM")));
  v6 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v5);
  v21 = 0u;
  v22 = 0u;
  v23 = 0u;
  v24 = 0u;
  v7 = objc_retain(v4);
  v8 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v21, v25, 16);
  if ( v8 )
  {
    v9 = v8;
    v10 = *(_QWORD *)v22;
    do
    {
      for ( i = 0; i != v9; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v22 != v10 )
          objc_enumerationMutation(v7);
        v12 = *(void **)(*((_QWORD *)&v21 + 1) + 8LL * (_QWORD)i);
        v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "objectForKeyedSubscript:", CFSTR("name")));
        objc_release(v13);
        if ( v13 )
        {
          v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "objectForKeyedSubscript:", CFSTR("id")));
          v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "objectForKeyedSubscript:", CFSTR("name")));
          objc_msgSend(v6, "setObject:forKeyedSubscript:", v14, v15);
          objc_release(v15);
          objc_release(v14);
        }
      }
      v9 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v21, v25, 16);
    }
    while ( v9 );
  }
  objc_release(v7);
  v18[0] = _NSConcreteStackBlock;
  v18[1] = 3254779904LL;
  v18[2] = sub_1001698C0;
  v18[3] = &unk_100718EE0;
  v19 = v6;
  v20 = self;
  v16 = objc_retain(v6);
  objc_msgSend(v17, "enumerateKeysAndObjectsUsingBlock:", v18);
  objc_release(v19);
  objc_release(v16);
  objc_release(v7);
  objc_release(v17);
}
