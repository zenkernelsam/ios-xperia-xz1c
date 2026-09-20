// -[DLWConfigReader rootCert] @ 0x100169294
id __cdecl -[DLWConfigReader rootCert](DLWConfigReader *self, SEL a2)
{
  id v2; // x20
  __int64 v3; // x1
  void *v4; // x0
  void *v5; // x22
  __int64 v6; // x19
  void *i; // x20
  void *v8; // x25
  void *v9; // x0
  void *v10; // x24
  void *v11; // x0
  void *v12; // x26
  void *v13; // x27
  void *v14; // x28
  void *v15; // x25
  id v17; // [xsp+0h] [xbp-130h]
  id obj; // [xsp+8h] [xbp-128h]
  __int128 v19; // [xsp+10h] [xbp-120h] BYREF
  __int128 v20; // [xsp+20h] [xbp-110h]
  __int128 v21; // [xsp+30h] [xbp-100h]
  __int128 v22; // [xsp+40h] [xbp-F0h]
  _BYTE v23[128]; // [xsp+50h] [xbp-E0h] BYREF

  v2 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader queryWithSection:](self, "queryWithSection:", CFSTR("MITM")));
  v17 = (id)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v3);
  v19 = 0u;
  v20 = 0u;
  v21 = 0u;
  v22 = 0u;
  obj = objc_retain(v2);
  v4 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v19, v23, 16);
  if ( v4 )
  {
    v5 = v4;
    v6 = *(_QWORD *)v20;
    do
    {
      for ( i = 0; i != v5; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v20 != v6 )
          objc_enumerationMutation(obj);
        v8 = *(void **)(*((_QWORD *)&v19 + 1) + 8LL * (_QWORD)i);
        v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "objectForKeyedSubscript:", CFSTR("name"), v17));
        if ( v9 )
        {
          v10 = v9;
          v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "objectForKeyedSubscript:", CFSTR("value")));
          if ( v11 )
          {
            v12 = v11;
            v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "objectForKeyedSubscript:", CFSTR("value")));
            v14 = objc_msgSend(v13, "length");
            objc_release(v13);
            objc_release(v12);
            objc_release(v10);
            if ( !v14 )
              continue;
            v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "objectForKeyedSubscript:", CFSTR("value")));
            v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "objectForKeyedSubscript:", CFSTR("name")));
            objc_msgSend(v17, "setObject:forKeyedSubscript:", v10, v15);
            objc_release(v15);
          }
          objc_release(v10);
        }
      }
      v5 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v19, v23, 16);
    }
    while ( v5 );
  }
  objc_release(obj);
  objc_release(obj);
  return objc_autoreleaseReturnValue(v17);
}
